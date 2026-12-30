# Abstention Calibration — Engine 5 design

Cordon One — Hybrid Reasoning, Engines Programme, Engine 5 of 7
(spec: `ENGINES-PROGRAMME.md` §Engine 5; proposal:
`ENGINES-TO-CONSIDER.md` item 5). Andrei's approval for all seven
engines: 2026-12-30 23:00 GMT ("Go them all" — parallel builds, one
clone and branch per engine). This engine's branch:
`engines/calibration`, built on the Stage 1 tools commit `55285ea`
(the latest readable `cordon-one/first-useful` tip at build start;
Stage 1's results document was not yet committed — this design is
written against the documented interfaces of
`docs/v1/SYMBOLIC-CONTROLLER.md`, and divergences, where the
as-built Stage 1 differs, are noted here rather than chased).

Everything built under this design is EXPERIMENTAL; the canonical
lineage does not move (s2400); nothing is a serving candidate and
nothing goes live.

## 1. Purpose

Stage 1 abstains by a single pool-CV threshold τ on the OP head's
maximum class probability (τ = 0.70 for the A2a heads, chosen as
the largest grid value whose pool out-of-fold coverage is ≥ 0.90).
That rule is principled and blunt: it sees one number. This engine
builds a calibration layer that decides answer vs abstain from the
full confidence picture of an attempted answer — OP-head
probabilities, PLACE/NUM head confidences, binding status, and the
Bleed state of the produced claim — fitted on the training pool's
cross-validation only, and measured against the τ rule on the
abstention pair the breakthrough mission ordered: **correct
abstention** and **over-abstention** (definitions: Stage 1 design
§13 — abstaining where the labelled operation is outside the
selector's trained classes is correct; abstaining where it is
inside is over-abstention).

Calibration can only ever *withhold* a claim. It can never create
one, upgrade a mark, or rescue a CONTRADICTED (already never
emitted). Its decision is taken after execution and claim-check,
before rendering, and every decision is logged with its inputs.

## 2. Baseline

The Stage 1 τ rule, recomputed from the same frozen artefacts
(Stage 1's saved heads and activation dumps in
`/root/cordon-diagnosis/runs/ctrl/`) under the identical protocol
as `ctrl_eval` mode=learned: answer iff the OP head's maximum
probability is ≥ τ (τ read from the heads file), binding succeeds,
and execution succeeds. As a build-verification step, this
engine's baseline aggregates must reproduce Stage 1's recorded
per-set learned rows (final correctness and abstention counts in
`/root/cordon-diagnosis/runs/ctrl/results/a2a-learned-*.tsv`)
exactly; any mismatch is a defect in this engine's machinery,
investigated before any calibrated number is reported.

Primary checkpoint: A2a (Stage 1's registered headline). The s2400
comparison is reported alongside if the artefacts permit, under
the identical protocol.

## 3. The calibrator

**Per-item confidence record.** For every item, the layer computes
(without any τ): the OP head's full probability vector — maximum
probability p1, margin p1 − p2, and entropy; the PLACE head's
maximum probability when the selected operation consumes a place
(1.0, marked unused, otherwise); per-span NUM confidences (the
minimum, over the spans the binder uses, of the tens- and
ones-head maximum probabilities); span-consistency flags (whether
each NUM-decoded value equals the span's literal value, which the
symbolic layer knows exactly); binding status; the executed
result's Bleed mark; and the item's final correctness under the
uncalibrated pipeline (the fit target on the pool; the measured
outcome on sealed sets).

**Form.** A binary logistic regression over the standardised
feature vector [p1, margin, entropy, place_conf, num_conf_min,
span_match] (span_match = 1 iff every used span decoded to its
literal value), trained by full-batch gradient descent in f64
(deterministic zero init; fixed settings registered here: lr 0.5,
epochs 300, L2 1.0 on weights, pool-OOF standardisation). The
output is P(final answer correct | the pipeline attempts it).

**Hard rules (not fitted, not tunable).** Binding failure →
abstain. Execution failure → abstain. Bleed CONTRADICTED →
abstain (never emitted in any case). Missing features → abstain.

**Decision.** Answer iff no hard rule fires and the calibrated
probability is ≥ θ.

## 4. Fitting discipline (hygiene)

- The calibrator is fitted **only** on out-of-fold pool records:
  5-fold cross-validation over the 180-item training pool (fold
  assignment identical to Stage 1's `ctrl_folds`, seed 501001).
  Each fold's heads (OP / PLACE / NUM) are trained on the
  fold-train rows under Stage 1's protocol and settings, with the
  L2 strengths fixed at the values Stage 1's full-pool CV chose
  (λ_OP = λ_PLACE = 1.0, recorded in Stage 1's training log) —
  the same construction Stage 1 itself used for its OOF τ
  (`ctrl_oof_maxprob` takes λ as given). This is a disclosed
  inheritance, not a sealed-data leak: λ was chosen from pool CV
  only.
- θ is chosen from the grid {0.50, 0.55, …, 0.95} as the largest
  value whose pool-OOF coverage (fraction of pool items answered)
  is ≥ 0.90 — the τ rule's own construction, applied to the
  calibrated probability — or 0.50 if none qualifies. Registered
  here, before any sealed measurement exists.
- Sealed items and their derived labels are **never** trained on,
  tuned against, or used to select θ, a feature, or a checkpoint.
  Sealed sets are measured once, after the calibrator and θ are
  frozen and this design is committed.

## 5. Measurement

Per sealed set (fit, gen, phr1, phr2, carry, code-fit, code-var)
and per family, for the τ baseline and the calibrated system,
side by side:

- correct abstention: count and rate over uncovered items
  (labelled operation outside the trained classes; code items are
  uncovered by construction);
- over-abstention: count and rate over covered items;
- coverage (fraction answered);
- FINAL CORRECTNESS overall and on covered items;
- Bleed mark distribution of answered claims.

**Reliability.** The full confidence/reliability curve, not just
the operating point: items binned by predicted probability (10
equal-width bins) with mean prediction, empirical correctness,
and count per bin — for the calibrated probability and, for
comparison, for the raw OP maximum probability — reported on the
pool OOF records and on each sealed set.

## 6. Bars (registered before building; Gate G5 of the spec)

The calibrated system passes iff, on the sealed sets in aggregate
and with no covered-family correctness loss on any set:

- correct abstention ≥ 90% (the programme's standing bar);
- over-abstention ≤ 10%;
- covered FINAL CORRECTNESS ≥ the τ baseline's on every set.

**Dominance** over the τ rule is claimed only if both sides of
the pair strictly beat the baseline's (higher correct abstention
and lower over-abstention) *and* the bars above are met. Anything
less is reported as what it is — a trade-off, a partial gain, or
a failure — never relabelled.

If Stage 1's sealed per-set learned results are not yet final
when this engine measures, the comparison stands against the
recomputed τ baseline of §2 (identical protocol, verified against
Stage 1's recorded rows), and the results document marks the
Stage 1-results cross-check as owed at integration.

## 7. Non-goals

No confidence *display*, no softened language ("probably" is not
an abstention). No change to the selector, its training, or the
pool. No topic- or sensitivity-driven abstention: evidence state,
not topic, drives the decision (UNKNOWN and UNVERIFIED are this
layer's business; UNAVAILABLE and DENIED are not). No serving
integration.

## 8. Implementation

`tools/calibration/calibration.cor` (driver) with the head
machinery it needs carried as a frozen copy of Stage 1's at
`55285ea` (provenance noted in the source header; Stage 1's own
tools are not modified). Symbolic state, executor, labels and the
Bleed claim-check are Stage 1's `tools/controller/ctrl_lib.cor`,
used unmodified. All Cordon, in-tree; the compliance gate must
pass on the final tree.

**Divergence found while building (recorded, not chased).** The
committed `55285ea` trainer carries gradient settings (lr 0.5,
CV 150 / final 300 / NUM 150 epochs) under which training
zeroes/explodes the weights — verified directly: fold NUM heads
trained at those settings score 0.13 on their own training rows.
Stage 1's artefacts (heads, dumps, results) were produced by the
archphase *working copy* of `controller.cor`, whose header
records the diagnosis and the as-built settings: **lr 0.02,
CV 400, final OP/PLACE 1000, NUM 500 epochs**. The committed tip
therefore does not reproduce Stage 1's training; the fix exists
only as an uncommitted working-copy modification. This engine's
fold training follows the as-built settings (OP/PLACE 400 epochs
at lr 0.02, NUM 500 at lr 0.02, via `cal_train_num`), and its
baseline (§2) uses Stage 1's saved heads — which is why the
baseline reproduces Stage 1's recorded rows exactly while a
from-committed-source retrain would not. Stage 1's own
reconciliation of its working copy with the committed tip is
Stage 1's business; it is flagged here because every later
engine will meet the same divergence.
