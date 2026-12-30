# Batched-GEMM restructure of the ACE burst path — design

*2026-12-30 · Commissioned by Andrei ("push more") as the kernel-level
lever named in TRAINING-THROUGHPUT.md §6. Rule of this work, inherited
from Surge: **faster, never different.** The restructure ships only if a
paired run proves bit-identity (window losses at every printed digit +
identical checkpoint manifest hash). Anything less is reported as an
experiment with the divergence characterised — never adopted, never
tuned to "close enough". Learning semantics are frozen; only kernel
structure changes.*

## 1. What the burst does today

Per optimiser step, `ace_burst` runs 16 lane-sequences (8 micro-batches
× 2 lanes) **sequentially**. Each lane is one `inf_forward_chunk`
(T ≈ 78 tokens) + one `inf_backward_ce_masked`, accumulating into the
lane's own zeroed `InfGrads`; after each micro-batch the two lane grads
are added into the accumulator `acc` in fixed order, and after 16 lanes
one AdamW step runs. Every GEMM inside a lane runs at M = T ≈ 78 rows.
Surge's profile: ≈48 GFLOPS effective (~10% of the silicon), bound by
small matmuls, fork/join density, and serial scalar sections.

## 2. The batching principle

A GEMM output element `C[i,j]` is a sum over the contraction index.
Batching **rows** across lanes changes nothing for an output element:
its operands and their accumulation order (contraction index ascending)
are untouched, and rows are mutually independent. Batching is therefore
bit-safe for exactly the GEMMs whose contraction is **not** the row
dimension:

- **Batchable** — every forward projection (`inf_mm_nn`: q/k/v/wo/w1/
  w3/w2, and the tied head via `inf_mm_nt_add`), and every backward
  **dX** product (`inf_mm_nt_add`: dxn from dlogits, dh_act, dxn from
  dh_gate/dh_up, dmix, dxn from dq/dk/dv/da/db). Per output element the
  contraction runs over K (or N) ascending, exactly as today.
- **NOT batchable** — every backward **dW** product (`inf_mm_tn_add`:
  dwte, g.w2/w1/w3/wo/wq/wk/wv/w_decay/w_beta). Here the contraction
  runs over the **row** dimension: today each lane's dW is a chain that
  starts from that lane's zeroed grad buffer and ascends that lane's
  rows; the 16 lane results are then added into `acc` one at a time.
  A single batched tn product would form one chain over all ~1,248
  rows — a different parenthesisation of the same sum, hence different
  rounding in general. Preserving bit-identity requires the per-lane
  chains, so **tn_add stays per-lane at M ≈ 78**. This is the excluded
  sub-part, excluded by arithmetic, not by effort.

Also kept per-lane, unchanged: RMSNorm forward (row-independent but
already parallel over rows) and backward (its `dg` accumulates over
rows — same parenthesisation argument as dW), the delta-rule and
sliding-window scalar sections (state recurrences; per-token serial
chains), the masked-CE softmax/loss (f64 accumulation order feeds the
printed losses), the embedding-grad scatter, and the order of
`inf_add_grads` into `acc` and of loss accounting.

By FLOPs, the batched sites are ≈ 2/3 of the GEMM work (all of forward,
the head, and the dX half of backward). The dW half of backward and all
scalar sections stay at today's shapes — Amdahl's law caps the gain
before it starts; §7 records the prior estimate.

## 3. Lane-aligned blocking — killing the one subtle divergence

`inf_mm_nn` has two row paths: full 4-row blocks (`inf_mm_nn_blk`, no
skips) and a remainder path for the last `M mod 4` rows that **skips
terms where A[i,k] == 0.0**. Skipping a zero term is not always a
no-op: adding `±0.0` can flip the sign of a zero accumulator
(`-0.0 + +0.0 = +0.0`), so a row's result can differ in zero-sign
depending on which path computed it. A naïve stacked GEMM (M = ΣTᵢ)
would move almost every lane's remainder rows onto the blocked path
and vice versa.

The batched kernels therefore use **lane-aligned blocking**: the
stacked matrix is processed as the concatenation of the per-lane
calls — for each lane, its own full 4-row blocks (same
`inf_mm_nn_blk`, absolute row indices into the stacked arrays), then
its own remainder rows through the same skip loop. Every row is
computed by exactly the path, with exactly the operands and order,
that computes it today. Divergence from this source is excluded by
construction, not merely by measurement.

The same discipline applies inside `inf_mm_nt_add16`: the current
kernel branches on shape (blocked transpose path iff M ≥ 8, K ≥ 16,
N ≥ 16; else a per-row dot-product fallback that forms `s` from 0.0
and adds it once). The batched version takes the branch **per lane**
with that lane's T, so a lane that would fall back today falls back
today-identically (this matters for the decay/beta products, whose
N = H = 8 always takes the fallback). The weight transpose in the
blocked path is a pure copy; computing it once per batched call
instead of once per lane changes no value (and removes 15/16 of the
transpose work).

Threading: parallelising the block loop across lanes cannot change
results — blocks write disjoint rows and each block's internal
accumulation is sequential within one thread (the same invariance
Surge proved for thread count). Gather/scatter between per-lane
buffers and the stacked scratch are pure copies.

## 4. Structure of the new path

Existing functions are **not modified**. The burst path gains a
parallel implementation; `burst` remains byte-for-byte the old code.

In `inf/inf_core.cor` (new code only):

- `inf_mm_nn16` — lane-aligned batched NN GEMM over stacked rows
  (offsets + per-lane T arrays), `add` semantics as `inf_mm_nn`.
- `inf_mm_nt_add16` — lane-aligned batched dX GEMM, per-lane branch
  selection, one shared transpose, fallback lanes handled in-place.
- `inf_mixer_fwd` / `inf_mixer_bwd` — the delta-rule and sliding-
  window scalar sections of `inf_forward_chunk` /
  `inf_backward_from_dlogits`, extracted **verbatim** (offsets become
  parameters), operating on one lane's buffers and state.
- `inf_forward_chunk16` / `inf_backward16` — the batched layer loop:
  per-lane row-local phases (embedding, RMSNorms, mixer sections,
  SwiGLU, residual adds) call the same per-lane code on per-lane
  buffers; every batchable GEMM gathers the 16 slabs into stacked
  scratch, runs **one** batched kernel at M = ΣTᵢ ≈ 1,248, and
  scatters back; every dW product runs per-lane at its site.
- `inf_dlogits_masked` — the dlogits/loss half of
  `inf_backward_ce_masked`, split so the batched driver can run it
  per lane before the batched backward (the original function is
  untouched and still calls the original backward).

In `tools/ace/ace_model.cor` (new code only): `burst16` subcommand —
same arguments, same pack loading, same shuffle/order/RNG stream,
same LR schedule, same freeze discipline as `burst`. Differences are
confined to execution: 16 states, 16 buffers (each allocated at the
exact cap of the pack-length slot it serves — the step's packs are
assigned to buffer slots in descending-T order, which permutes only
scratch, never arithmetic), 16 grad buffers, one stacked scratch.
Loss accounting and `inf_add_grads` run in the original pack order;
the AdamW step is the existing call on the same accumulator.

Memory (honest): the price of 16 lanes is 16 grad buffers (≈ 1.26 GB)
and 16 activation buffers whose dominant term is the delta layers'
`S_prev_hist` (T·H·HD·HD floats ≈ 128 KB/token/lane-layer, inherent
to exact BPTT). Total RSS is expected ≈ 2–2.5 GB vs ≈ 0.9 GB today;
runs use `modula-agent-run` (MODULA_AGENT_MEMORY=4G if the default
3G binds). This is a real cost and is reported with the result.

## 5. Equivalence protocol (stated in advance)

Surge's paired run, unchanged: identical 100-step bursts from
`runs/v2gate/checkpoints/s2400` on the pv-l1-a1 mix (steps=100,
lr=1.5e-4, seed=501001, base_step=2400), in verified quiet gaps (no
other ace-model process; gap confirmed twice, 20 s apart), nice −5,
`OMP_NUM_THREADS=8 OMP_WAIT_POLICY=PASSIVE` for both configs (Surge's
shipped hygiene; the baseline binary under this env is the reference
that produced manifest `7a7e2328…95`).

- **A** = current binary (`/root/cordon-ace/build/ace-model burst`).
- **G** = new binary (`burst16`).
- **Pass bar (the obligation):** window losses at steps 25/50/75/100
  identical at every printed digit, per-family losses identical, and
  the frozen checkpoints' manifest hashes **identical**. Any
  divergence → the build is reported as an EXPERIMENT with the first
  divergent step and the divergent quantities characterised; it is
  not adopted and not re-tuned.
- Timing: tok/s = tokens ÷ wall per config, quiet window; a second
  contended reading is reported separately if the box refuses to stay
  quiet, never blended.

## 6. What could still diverge (named in advance)

1. A transcription slip in the extracted mixer sections — the paired
   run catches any numeric consequence at step 25 already.
2. An accumulation-order assumption above that is wrong somewhere
   subtle (e.g. a kernel whose inner loop order depends on M beyond
   the blocked/fallback branch) — again, the paired run is the
   arbiter; the first divergent window localises it.
3. Zero-sign flips via a path not covered by lane alignment — §3
   covers both GEMM kernels' row paths; the elementwise phases are
   per-lane identical code.

## 7. Prior estimate (to be graded against the measurement)

Batched sites ≈ 2/3 of GEMM FLOPs move from M ≈ 78 to M ≈ 1,248,
transpose work drops 16×, and GEMM fork/join count drops ~16×.
Unchanged: all dW GEMMs, delta/attention scalar sections, RMSNorm
backward. Prior: **1.3–1.9× on a quiet box** (≈ 700–1,000 tok/s). The
≥ 1,000 tok/s contract target may or may not fall to this build; the
report will say which, with the profile of what remains.

## 8. Results (2026-12-30)

Paired run executed exactly as §5 pre-stated (script retained at
`/root/gemm-tools/paired-gemm.sh`, logs in `/root/gemm-tools/logs/`,
summary `summary-20261230T100558.txt`). Each config ran in a verified
quiet gap (no other ace-model process; the waiter held ~4.8 h across
the representation investigation's r2 burst and the architecture
phase's C1 burst rather than contend). One defect was found and fixed
during bring-up: the stacked accumulators for dh_act and dmix were
not zeroed before their accumulating nt_add16 calls (the per-lane
originals zero their targets); the first smoke run stopped on the
gradient-norm guard, the fix restored exactness, and no run after the
fix diverged anywhere.

**Equivalence — PROVEN, at the obligation's full bar.**

| Config | Window losses 25/50/75/100 | Manifest | Cold loss |
|---|---|---|---|
| A (stock `burst`) | 1.0443041564683333 / 0.21821447294304522 / 0.12264631978539473 / 0.06282858634095588 | `7a7e23285d5c0dbd7857b7e75a3655a314ba6c52294ded1a9b7188ca54dacd95` | 0.10420590162042566 |
| G (`burst16`) | identical at every printed digit | **identical** | identical |
| A2 (stock repeat) | identical at every printed digit | **identical** | identical |

Per-family losses (pv, code) also identical at every window in all
three runs. The restructured path *is* the current path, byte for
byte — the lane-aligned blocking argument of §3 held in full,
including the remainder-row zero-skip paths and the per-lane
blocked/fallback branch in the head and decay/beta products.

**Timing — no gain. The §7 prior (1.3–1.9×) is REFUTED.**

| Config | Wall (s) | tok/s |
|---|---|---|
| A (stock) | 232.48 | 540.4 |
| G (`burst16`) | 244.62 | 513.6 |
| A2 (stock) | 267.30 | 470.0 |

The two stock runs differ by 15% between windows — cross-window
variance on this box is large even under gap discipline — and G sits
between them. There is **no measurable speed difference** in either
direction. A 1.3× gain would have been unmissable; it is not there.

Why: `inf_mm_nn_blk` re-streams the entire B (weight) matrix for
every 4-row block. Total B traffic is ~invariant to batching — 19
blocks × 16 lane calls ≈ 304 B-passes today vs 312 blocks × 1 call
batched — and the kernel is bound by that L3 streaming, not by launch
count or fork/join density. Batching lanes changed *who calls* the
kernel, not the kernel's B-reuse factor (4 rows per B pass), which is
the actual bottleneck. Gather/scatter adds ≈ 0.5 GB/step of copies
(~2% of step time) — not the cause; the cause is structural.

Cost side: `burst16` peaks at ≈ 3.4 GB RSS vs ≈ 0.9 GB for the stock
burst (16 grad buffers + 16 exact-BPTT activation buffers) — a real
operational cost on a shared box, for zero measured speed.

**Verdict: KEEP AS EXPERIMENT — do not adopt as the default path.**
The build's obligation was bit-identity, and that is proven outright;
but adoption is a speed decision, and on speed the measurement is
neutral with a 3.7× memory premium. The stock path stays default.

**The next lever, precisely specified by this result:** a panel
kernel — process ≥ 16 rows per B pass (several `inf_mm_nn_blk` row
groups sharing one streamed B tile, with B tile-resident in L1/L2),
which raises the B-reuse factor while keeping every output element's
k-ascending accumulation untouched, hence stays bit-identical in
principle. Expected prize: up to ~4× on the GEMM-bound fraction if B
streaming is truly the binding constraint (this run's evidence says
it is). That is a separate build with the same paired-run obligation,
and it should be proven on the stock path's kernels directly — if it
lands, it speeds up *every* caller (burst, probe, V1/V2 training),
not just a batched burst.
