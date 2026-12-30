# Training Throughput — the ACE burst path

*2026-12-29/30 · Training-throughput engineering, commissioned by Andrei
23:15 GMT ("create new engines to make everything much better"), channelled
at the bottleneck he surfaced himself: the ACE burst path at ~530 tok/s
against the V2 contract target of ≥1,000 tok/s.*

**Rule of this work: faster, never different.** Learning semantics are
frozen — same mixes, same order, same hyperparameters, same checkpoint
format. Every optimisation below ships only with a paired-run equivalence
proof; anything that cannot prove equivalence is reported as an
experiment, not shipped.

## 1. Field measurement (the number to beat)

pv-l1-a1 burst (the first demonstrated learning result): 800 steps,
1,002,363 tokens, ≈2.36 s/step at 1,253 tokens/step → **≈530 tok/s**
(wall-clock estimate from process start to probe handover, box otherwise
quiet).

## 2. Profile of the burst path

Machine and envelope:

| Fact | Value |
|---|---|
| Host CPU | AMD EPYC-Milan, 6 physical cores / 12 vCPU (SMT-2), 32 MiB L3 |
| Agent slice quota (`user-0.slice` cpu.max) | 800000/100000 = **8 vCPU** |
| Slice throttling (cumulative, 2026-12-29 23:16) | nr_throttled 82,666 periods · 30,189 s throttled |
| Burst process while training | 12 threads, ~900 MB RSS, 7.0–7.7 cores sustained |
| Build flags (compiler-embedded) | `-std=c++20 -O3 -march=native -ffp-contract=off -fopenmp` |

The build is already `-O3 -march=native` with FP contraction explicitly
OFF (a deliberate semantics guard). There is no compiler-flag win to be
had; anyone proposing `-ffast-math` is proposing different mathematics.

Burst structure (`tools/ace/ace_model.cor`, kernels in `inf/inf_core.cor`):
per optimiser step, 8 micro-batches × 2 lanes run **sequentially**; each
lane is one forward + one masked-CE backward. Parallelism exists only
*inside* kernels, via Cordon `parallel for` → OpenMP
(`#pragma omp parallel for schedule(static)`), 18 sites in `inf_core.cor`.
Every one of those sites is per-element or per-row independent (the
codebase already documents this for RMSNorm rows), and the one reduction
(the AdamW gradient norm, `inf_sq_norm`) is a serial f64 accumulation.
**Consequence: kernel results are bit-invariant to the OpenMP thread
count** — each output element is accumulated by exactly one thread, in
the same order, whatever the thread count is.

Where the time goes (estimates from config arithmetic, L6/D512/H8/
MLP1408/W128, V=768):

- ≈90 MFLOP/token forward+backward → at 530 tok/s ≈ **48 GFLOPS
  effective**, roughly a tenth of what 8 EPYC vCPUs can do on dense f32.
  The kernels are small (matmul M≈78 rows per lane-sequence) and
  memory/latency-bound, not FLOP-bound.
- **OpenMP oversubscription:** libgomp spawns 12 threads
  (hardware_concurrency) against an 8-vCPU cgroup quota — 1.5×
  oversubscribed. The slice's throttle counters show the cost is real.
- **Spin-wait burn:** libgomp's default wait policy spins idle threads
  for a long window before sleeping. The burst has long serial sections
  (tokenisation/packing at start, per-token delta-rule scalar loops,
  softmax, checkpoint freeze) during which 11 spinning threads consume
  the same quota the next parallel section needs.
- **Fork/join density:** dozens of parallel regions per lane-sequence ×
  12,800 lane-sequences per 800-step burst — each region entry is a
  synchronisation the quota pays for.

Hypothesis, in order: (1) cap OpenMP threads at the quota (8);
(2) passive wait policy so idle threads sleep instead of spinning.
Both are scheduling-only changes: by the invariance argument above they
must reproduce the baseline loss trajectory **bit-for-bit**, and the
paired run below tests exactly that.

## 3. Paired-run equivalence protocol

Stated in advance: identical 100-step bursts from the sealed gate
checkpoint (`runs/v2gate/checkpoints/s2400`) on the pv-l1-a1 mix
(steps=100, lr=1.5e-4, seed=501001, base_step=2400), differing ONLY in
the OpenMP environment. Configs: **A** = current environment (baseline),
**C** = `OMP_NUM_THREADS=8 OMP_WAIT_POLICY=PASSIVE`, **A2** = baseline
repeated, to bound run-to-run drift. Pass bar: per-step window losses
(steps 25/50/75/100) agree to ≤1e-3 — with bit-identity expected — and
tok/s compared as tokens ÷ wall on the same mix, each run executed in a
verified gap (no other ace-model process on the box) at nice −5, the
coordinator's own priority. Runs executed by
`/root/cordon-throughput/paired-run.sh` (final version sha256
f7247bbe790bd460d3f962bbac56c2385c048651b21ab2289c2db4ebb7ada9f8),
which refuses to start a config while any burst or probe is active and
re-confirms the gap (two clear checks 20 s apart) before every config.

## 4. Results

All three runs: 100 steps, 125,640 tokens, rc=0.

**Equivalence — PROVEN, stronger than the bar.** Config C reproduced
config A **bit-for-bit**: identical window losses at every printed digit
(steps 25/50/75/100: 1.0443041564683333 / 0.21821447294304522 /
0.12264631978539473 / 0.06282858634095588), identical per-family losses,
identical token counts — and the frozen output checkpoints of **all
three configs** carry the **identical manifest hash**
`7a7e23285d5c0dbd7857b7e75a3655a314ba6c52294ded1a9b7188ca54dacd95`
with identical cold-reload loss 0.10420590162042566. The baseline is
itself deterministic (A ≡ A2), and the scheduling change does not
merely approximate the current path; it *is* the current path, byte
for byte.

**Timing — read with the contention caveat.** The runs executed on a
night when the agent slice was shared with several other heavy tracks
(atomic a2/a3, representation r0/r1/r3, mind-probe), so absolute rates
are window-dependent:

| Config | Env | Wall (s) | tok/s | Window |
|---|---|---|---|---|
| A | baseline (12 threads, spin) | 1,733.34 | 72.5 | heavily contended (load 11–17) |
| C | 8 threads, PASSIVE | 236.73 | 530.7 | quiet |
| A2 | baseline repeat | 2,529.45 | 49.7 | heavily contended (repr r3 concurrent) |

**Timing verdict, stated plainly:** the two baseline runs differ from
each other by 1.46× (72.5 vs 49.7 tok/s) purely from window luck, while
C's quiet-window 530.7 tok/s **equals the historical uncontended field
rate** (~530 tok/s, §1). There is therefore **no evidence that the
scheduling change speeds up an isolated burst** — and no evidence it
slows one down. What it provably does is stop the burst from wasting
the shared envelope: 12 threads competing for an 8-vCPU quota (1.5×
oversubscription) and idle threads spin-burning quota during serial
sections are costs the *slice* pays, most visible exactly when other
tracks share the box. The change ships as scheduling hygiene with
bit-identical semantics — **not** as a speed claim.

## 5. What ships, and where

`tools/ace/ace_loop.py` now injects two environment defaults into every
subprocess it launches (probe and burst alike), each overridable by
exporting the variable beforehand:

- `OMP_NUM_THREADS=8` — match the thread pool to the slice's 8-vCPU
  quota instead of the host's 12 hardware threads.
- `OMP_WAIT_POLICY=PASSIVE` — idle OpenMP threads sleep instead of
  spin-burning shared quota during serial sections.

Direct shell launches of `ace-model burst` (e.g. the atomic programme's
runall scripts) should export the same two variables; the values are
semantics-neutral by the §2 invariance argument and the §4 bit-identity
proof.

## 6. The honest ceiling

The ≥1,000 tok/s contract target is **not** reached by scheduling. On a
quiet box the burst path runs ≈530 tok/s with or without this change.
What the measurement actually shows:

- The 8-vCPU slice quota is a hard envelope, but the path is not
  quota-saturated on useful work: at ~530 tok/s it sustains ~7–7.7
  cores of the 8 available while delivering only ≈48 GFLOPS effective
  — about a tenth of the silicon's dense-f32 capability. The loss is
  inside the kernels: small matmuls (M≈78 rows), dozens of OpenMP
  fork/joins per lane-sequence, and serial scalar sections (delta-rule
  loops, softmax) between them.
- Under multi-track contention the same burst measured 49.7–72.5 tok/s:
  tonight the *shared envelope*, not the code, was the binding
  constraint on wall-clock progress. Any future tok/s figure quoted
  without its window's load is not a measurement.
- The next real lever is kernel-level: batching the 16 lane-sequences'
  matmuls into larger GEMMs (raising M from ~78 toward ~1,248) while
  preserving each output element's accumulation order — the one
  restructuring that can stay bit-identical — or accepting a
  tolerance-bounded (not bit-identical) kernel rewrite under the
  paired-run protocol in §3. That is a build of its own, with its own
  equivalence proof obligation; it is recorded here as the identified
  next step, not smuggled into this change.
