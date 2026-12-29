# Phase 3 — Compute profile and parallelisation of the V1 training workload

Mission: CORDON REFINEMENT 01, phases 3+4 (profile, optimise the largest
measured bottleneck, integrate into the shared runtime). All measurements
from 29 December 2026 on the VPS (12 vCPU AMD EPYC-Milan, AVX2), taken on
scratch copies of the real workload: same declaration, same corpus, resumed
from the verified s73728 checkpoint, 192 steps per run. The live trainer
was never touched; it ran at 439.5 tok/s throughout (step 85,056 at the
time of writing).

## The baseline and why it used ~1.6 cores

Andrei's baseline: the live V1 trainer sustains **439.5 tok/s** (440.65
lifetime at s73728) on a 12-core box. Freezing the legacy runs did not move
it. The profile shows why — the ceiling is structural, in three layers:

1. The trainer is *launched* under a two-core CPU quota with
   `OMP_NUM_THREADS=2` (see MEASUREMENTS.md reproduction block).
2. The only OpenMP region in the training path was the two-lane
   `parallel for` in `v1_update` (one lane per sequence, batch = 2).
   Raising `OMP_NUM_THREADS` to 8 on the unmodified binary changed
   nothing (segment 452 vs 445 tok/s, same ~1.55 cores): there was no
   other parallel work for extra threads to do.
3. Every math kernel in `inf/inf_core.cor` (the shared Inf runtime) was
   serial: `inf_mm_nn`, `inf_mm_tn_add`, `inf_mm_nt_add`, the AdamW
   elementwise pass, everything.

perf (32,179 samples, baseline binary, evidence
`phase3-perf-baseline-2026-12-29.log`), self-time shares of loop cycles:

| Kernel | Share |
|---|---:|
| `inf_mm_nn` | 37.7% |
| `inf_mm_tn_add` | 18.3% |
| `inf_mm_nt_add` (incl. its `mm_nn` child) | ~23.9% |
| `inf_adamw_arr` | 7.2% |
| scalar forward sections (delta rule, attention, head logits, norms) | ~8.4% |
| scalar backward sections (BPTT, CE) | ~7.0% |

The three GEMM kernels are ~70% of loop time; backward is ~58% of the
step, forward ~33%, AdamW ~8% (phase timers, instrumented build:
fwd 135.0 ms, bwd 230.8 ms, add-grads 4.6 ms, adamw 29.5 ms per step at
the round-1 configuration).

## The change (all in Cordon, shared runtime `inf/inf_core.cor`)

Parallelise the kernels along axes that keep every output element's
accumulation order exactly as before, so results are **bit-identical**:

- `inf_mm_nn`: 4-row blocks extracted to `inf_mm_nn_blk`; blocks write
  disjoint C rows → `parallel for` over blocks (≥4 blocks).
- `inf_mm_tn_add`: same pattern (`inf_mm_tn_blk`, disjoint dW rows).
- `inf_mm_nt_add`: its W-transpose build parallelised by 16-wide blocks
  (`inf_transpose_blk`, pure copies); the GEMM itself inherits `mm_nn`.
- `inf_adamw_arr`, `inf_add_arr`, `inf_fill_val`: `parallel for` over
  elements for arrays ≥ 65,536 (elementwise-independent).
- `inf_rmsnorm_fwd`: rows parallelised (`inf_rmsnorm_fwd_row`).
  `inf_rmsnorm_bwd` deliberately left serial: it accumulates `dg` across
  rows, so row parallelism would race and reorder the sum.
- The tied LM head, forward and backward, was a hand-rolled serial
  triple loop; it now goes through the GEMM kernels
  (`inf_mm_nt_add` for logits, `inf_mm_nn` + `inf_mm_tn_add` for the
  backward), with per-element accumulation order preserved (over d, v
  and t respectively, all ascending as before).
- Flat elementwise maps in forward/backward (residual adds, SwiGLU and
  its derivative, buffer zeroing/copies over T·D and T·MLP) flipped to
  `parallel for` — each is a pure per-element map.
- `one/v1/model.cor` `v1_update`: the two lanes now run serially. The
  kernels own the parallelism; a lane-level OpenMP region would nest the
  kernels' regions, and nested OpenMP regions execute serially — that
  nesting was the original two-core cap.

Not changed: `inf_sq_norm` (a parallel reduction would reorder the f64
sum), the delta-rule and attention BPTT sections (genuinely sequential
state), the compiler, and the codegen flags (`-ffp-contract=off` stays:
FMA contraction would change numerics).

## Results (192 steps from s73728, segment throughput)

| Configuration | Segment tok/s | vs baseline | Cores used |
|---|---:|---:|---:|
| Baseline binary, OMP=2 PASSIVE (live config) | ~445 | 1.01× | ~1.57 |
| Baseline binary, OMP=8 PASSIVE | ~452 | 1.03× | ~1.55 |
| Round 1 (GEMM + elementwise kernels), OMP=8 PASSIVE | 567 | 1.29× | ~3.0 |
| Round 2 (+ head GEMMs, rmsnorm rows, flat maps, transpose), OMP=6 | 683 | 1.55× | ~3.9 |
| **Round 2, OMP=8 PASSIVE** | **766** | **1.74×** | **~4.2** |
| Round 2, OMP=12 PASSIVE | 676 | 1.54× | ~4.0 |
| Round 2, OMP=10 ACTIVE | 422 | 0.96× | ~8 (spin) |

OMP=8 is the sweet spot on this shared box; 12 oversubscribes against
production and the live trainer, and ACTIVE spin-waiting is a clear loss
(it burns the quota the serial sections need). Peak RSS is unchanged
(1,054 MiB train peak vs 1,055.89 baseline).

## Numerical equivalence: bit-identical

- After 192 steps from s73728, the round-2 binary's checkpoint files are
  byte-identical to the baseline binary's: `model.cinf` sha256
  `231438a9…`, `m.cinf` `e3f75174…`, `v.cinf` `6c7c6d71…` in both runs
  (only `cursor.txt` differs — it records wall/CPU time). Losses match
  the live binary's own log at steps 73,792 / 73,856 / 73,920 to all
  printed digits.
- Resume proof with the new binary: `RESUME_PASS` (save → reload → next
  update digest identical).
- Strict development suite with the new binary on s73728 reproduces the
  recorded scores exactly: neural 0/50, neural-think 1/50,
  model01-assisted 8/50, workspace 18/50, GATE0=0, checkpoint sha
  `f8a6446f…` as in MEASUREMENTS.md.
- Product suite: `PRODUCT_PASS turns=18 reloads=2
  unintended_mutations=0` (18/18). Integrity: `ALL INTEGRITY PROOFS
  PASSED (46 checks)` (46/46). Compiler fixpoint: `FIXPOINT OK`.

## Adoption recommendation for the live lineage

The improvement is a new trainer binary plus a new launch configuration;
both are proven against the lineage's own checkpoint format:

- The new binary resumed from s73728 (a checkpoint written by the *old*
  binary) and produced a bit-identical continuation — cross-binary
  adoption at a checkpoint boundary is exactly the trainer's durable
  resume mechanism, and it is verified, not assumed.
- **READY to apply at the next checkpoint boundary** (s90112, or any
  later 8,192-step save): write `checkpoints/v1/pause`, let the trainer
  save and exit, relaunch the same `run 131072` command with the new
  binary and `OMP_NUM_THREADS=8 OMP_WAIT_POLICY=PASSIVE`, raising the
  scope `CPUQuota` from 200% to 800% (keep `MemoryMax=5G`, no swap;
  CPUWeight can stay low so production wins under contention — the
  measured 766 tok/s was obtained at nice 19 alongside the live box
  load). Expected effect: the remaining ~46,000 steps (~10.0M tokens)
  take ~3.6 h at 766 tok/s instead of ~6.3 h at 439.5 tok/s — roughly
  2.7 hours saved on this run, and every later run starts faster.
- This was **not** applied by Phase 3: the main chat applies it, or
  leaves the current binary to finish, as a separate decision.

## Remaining blockers and next candidates (measured, not speculative)

- The delta-rule and sliding-window attention sections (forward +
  BPTT) are still serial: ~15% of the original loop. They parallelise
  over heads (each head owns its state), but at 128 small OpenMP
  regions per layer-chunk the fork/join overhead needs a persistent
  worker pool in the runtime to pay off — that is the Compute Engine's
  next step, not a loop flip.
- `inf_mm_tn_add` re-reads dY once per k-block (~2.4 GB/step of L3
  traffic across layers). A 2-D-tiled variant keeps the per-element
  accumulation order (i ascending) while cutting traffic several-fold;
  it is the largest single remaining kernel inefficiency.
- `inf_sq_norm` (~10 ms/step serial) can only be parallelised by
  changing the f64 accumulation order — a numerics decision, not an
  optimisation detail; left for an explicit call.
- `-ffp-contract=off`: enabling FMA contraction would raise the GEMM
  ceiling further but changes results bit-wise; likewise a numerics
  decision for Andrei, not taken here.
- The Phase 3 research shortlist document referenced from the earlier
  phases was not found in the branch docs or coordinator notes
  (searched 29 Dec); this phase proceeded measurement-first from the
  mission's own candidate list, which the profile then ranked.
