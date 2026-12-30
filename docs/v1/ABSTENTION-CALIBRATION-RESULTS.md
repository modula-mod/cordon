# Abstention Calibration — Engine 5 results

Design and registered bars: `docs/v1/ABSTENTION-CALIBRATION.md`.
Fixtures and artefact map: `tools/calibration/calibration_fixtures.md`.
Branch `engines/calibration` on Stage 1's tools commit `55285ea`.
Everything EXPERIMENTAL; lineage unmoved; nothing live.

## What was built

A post-pipeline calibration layer in Cordon
(`tools/calibration/`): for every attempted answer it records the
OP head's probability geometry (max prob, margin, entropy), the
PLACE head's confidence, per-span NUM confidences, span-consistency
(NUM-decoded value vs the span's literal value), binding status and
the Bleed mark; a binary logistic calibrator over those features —
fitted **only** on 5-fold out-of-fold pool records (pool-CV
attempts 178/180, attempt correctness 172/178) — outputs
P(correct | attempt), and the system answers iff no hard rule
fires (binding failure, execution failure, CONTRADICTED) and the
calibrated probability is ≥ θ. θ was chosen by the registered
rule (largest grid value with pool-OOF coverage ≥ 0.90): **θ =
0.95** (A2a; pool-OOF coverage at θ 0.961, answered precision
0.994). The s2400 comparison calibrator chose θ = 0.85.

The baseline is Stage 1's τ rule (τ = 0.70, A2a heads), recomputed
from the same frozen heads and dumps. **Verification: the
baseline reproduces Stage 1's recorded per-item learned rows
exactly on all seven sealed sets** (final / abstentions / PROVEN:
fit 59/1/59, gen 50/9/50, phr1 0/42/18, phr2 3/37/16, carry
32/0/60, code-fit 0/9/6, code-var 0/14/2), and reproduces Stage
1's own train-set eval (176/180) on the pool. The comparison
below is therefore against Stage 1's numbers, not a re-imagining
of them. (Stage 1's results document was not yet committed when
this engine measured; the cross-check above stands in for it and
the Stage 1-results reconciliation is owed at integration.)

## The abstention pair — A2a (primary)

Per set: correct abstention over uncovered items; over-abstention
over covered items; FINAL CORRECTNESS of answered claims.

| set | uncovered n | correct abst: τ → cal | covered n | over-abst: τ → cal | covered final: τ → cal |
|---|---|---|---|---|---|
| fit | 0 | — | 60 | 1/60 (.017) → **0/60 (.000)** | 59 → **60** |
| gen | 0 | — | 60 | 9/60 (.150) → **1/60 (.017)** | 50 → **58** |
| phr1 | 48 | 31/48 (.646) → **32/48 (.667)** | 12 | 11/12 (.917) → **3/12 (.250)** | 0 → **2** |
| phr2 | 30 | 20/30 (.667) → 4/30 (.133) | 30 | 17/30 (.567) → **11/30 (.367)** | 3 → **10** |
| carry | 60 | 0/60 (.000) → **28/60 (.467)** | 0 | — | — |
| code-fit | 15 | 9/15 (.600) → 0/15 (.000) | 0 | — | — |
| code-var | 16 | 14/16 (.875) → 0/16 (.000) | 0 | — | — |
| **aggregate** | **169** | **74/169 (.438) → 64/169 (.379)** | **162** | **38/162 (.235) → 15/162 (.093)** | up on every set |

## The abstention pair — s2400 (comparison)

Same shape, worse on the uncovered side: correct abstention
130/169 (.769) → 12/169 (.071); over-abstention 15/162 (.093) →
13/162 (.080); covered final: fit 59 → 59, gen 52 → 52,
phr1 0 → 1, phr2 1 → 2. The τ rule on s2400 was already strong on
carry (59/60 correct abstentions); the calibrator answers all 60.

## Reliability (the full curve, not the operating point)

Pool OOF (attempts, binned by predicted probability; mean
prediction → empirical correctness): the raw OP probability is
honestly graded (bin .4: .456 → .80; bin .5: .538 → 1.0; bin .8:
.860 → .966; bin .9: .942 → .965). The fitted calibrator's pool
probabilities saturate — all 178 attempts land in bin 9 (mean
.966, empirical .966) — because the features nearly separate the
pool's few failures; on pool data the calibrator is close to a
binary switch, and its pool curve must not be read as a graded
probability.

On sealed sets the saturation becomes miscalibration, and this is
the engine's central reliability finding: the calibrated
probability says ≈ .95–.97 on essentially every attempt, while
empirical correctness in that same top bin is 1.00 (fit, n=60),
.983 (gen, n=59), .533 (carry, n=60), .20 (phr2, n=50), .0625
(phr1, n=48) and .00 (code-fit, n=15). The raw OP probability, by
contrast, stays graded out-of-pool (phr1 bins .37–.90 carry
empirical 0.0–.15; code-fit spreads across bins .37–.83, all
empirical 0). Full bin tables are in the run logs
(`runs/engines/calib/eval-*.log`).

## Gate verdict (G5, as registered)

- Correct abstention ≥ 90%: **FAIL** — calibrated .379 aggregate
  (baseline .438 also fails). Per set, the calibrated system
  collapses exactly where the labelled operation's *family never
  appears in the pool* (code: .600/.875 → .000; spell and round
  families in phr2: → .000) and improves where the uncovered
  material is structurally adjacent to the pool (carry .000 →
  .467; phr1 .646 → .667).
- Over-abstention ≤ 10%: **PASS** (calibrated .093 aggregate;
  baseline .235 fails).
- Covered FINAL CORRECTNESS ≥ baseline on every set: **PASS**
  (fit 60 ≥ 59, gen 58 ≥ 50, phr1 2 ≥ 0, phr2 10 ≥ 3; s2400 also
  no-loss). On covered material the calibrator is a clear win:
  it rescues most of the τ rule's false refusals (gen
  digit_value over-abstentions 5 → 0; phr1 howmany 11 → 3) and
  converts them into correct answers.
- **Dominance: NOT claimed.** One side of the pair strictly
  improves, the other strictly worsens. Gate G5 fails.

## Diagnosis (specific, preserved with the checkpoint)

The failure is in the signal, not the fit. The pool contains only
covered items, so a pool-fitted calibrator can only learn what a
*correct covered attempt* looks like. Uncovered families whose
prompts drive the same surface signature — a confident OP head, a
NUM decode that matches its span, a clean execution — are
indistinguishable from correct covered attempts in this feature
space: the OP head was never trained to *not* fire on them, and
its confidence carries no coveredness information for families
absent from the pool. Where raw OP probability happens to be low
on such families (code prompts under τ), the crude τ rule keeps
an accidental advantage the fitted combination overrides. No
pool-only fitting can manufacture the missing signal; making
correct abstention learnable needs either a coveredness signal
the current heads do not emit (e.g. a trained OOV/rejection
class — a selector change) or negative material in training —
both are Stage 2 decisions for Andrei, not tuning within this
engine's hygiene. The calibrator artefact, decision logs and
this diagnosis are preserved in
`/root/cordon-diagnosis/runs/engines/calib/`.

What this engine did establish: calibration over the full
confidence picture strictly dominates the τ rule **on covered
material** (over-abstention .235 → .093, covered correctness up
on every set, no covered loss anywhere) — the layer is worth
keeping as the covered-side decision rule, behind an uncovered
guard it cannot itself provide.

## Compliance

`COMPLIANCE: PASS — no foreign implementations beyond 29
inventoried migration blocker(s)` and `FOREIGN-GATE: PASS` on
this branch's final tree. All code is Cordon, in-tree
(`tools/calibration/`); Stage 1's tools are unmodified (the head
machinery is a frozen copy, provenance in the source header; the
one behavioural divergence found — Stage 1's committed gradient
settings vs its as-built working copy — is recorded in the
design, section 8).
