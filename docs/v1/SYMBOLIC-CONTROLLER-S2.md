# The Learned Symbolic Controller — Stage 2 design

Cordon One — Hybrid Reasoning, Stage 2. Approved by Andrei
2026-12-31 01:12 GMT: "Approve Stage 2: widen the selector's
training material — sealed evaluation untouched."

Stage 1 (docs/v1/SYMBOLIC-CONTROLLER.md,
docs/v1/SYMBOLIC-CONTROLLER-S1-RESULTS.md) proved the machinery
(executor 100% on every operation, oracle 60/60 on every sealed
set, Bleed CONTRADICTED = 0) and produced a precise negative
result: a selection head trained on the pool's four canonical
forms inherits the forms, not the operations (learned hybrid:
phr1 0/60, phr2 3/60; composition 0/60; the deterministic router
dominates it on this material). Stage 2 changes exactly one
variable — the selector's training material — under the hygiene
rules Stage 1 established. Everything else (features, head
architecture, optimiser, settings, tau rule, executor, sealed
sets) is held identical, so the comparison attributes its
outcome to the material and to nothing else.

## 1. What widens, and how

**Generation grammar.** A Cordon generator
(tools/controller/stage2_gen.cor) produces training-side items
programmatically from the frozen pool's own structures: for each
of the 12 operations of the Stage 1 vocabulary it emits items
from a bank of surface templates, with operands drawn from a
deterministic LCG stream. Every item's expected answer is
computed by the Stage 1 symbolic executor at generation time,
and every item's selection label is afterwards derived
mechanically by the Stage 1 label derivation (extended only
where a new family needs a rule, section 3) and verified by
execution: executing the labelled (operation, arguments) must
reproduce the item's expected answer, at 100%, or the corpus is
rejected. No answer is hand-written anywhere.

**Template banks, disjoint by construction.** Each operation has
two template banks: bank A (4 templates per operation) feeds
training; bank B (3 templates per operation) feeds the held-out
variant set only. No bank-B template text appears in training.
Operand streams are likewise disjoint (separate LCG seeds:
training 602311, held-out 917431). The held-out set therefore
measures selection on phrasings the selector has never seen,
produced by the same grammar — the claim Stage 1 failed.

**Counts.** Widened training material: 48 items per operation x
12 operations = 576 items. Combined training corpus: the frozen
180-item pool + 576 = 756 items. Held-out variant set: 20 items
per operation x 12 = 240 items.

**Seal before training.** The generator and a corpus manifest
(tools/controller/stage2_corpus_manifest.md) recording the
sha256 of the widened training file and of the held-out file
are committed BEFORE any training run uses the widened material.
The held-out file's hash in that commit is its seal: the set is
never trained on, never tuned against, and its items are never
inspected to adjust the training corpus.

**Sealed evaluation is untouched.** The Stage 1 sealed sets
(fit, gen, phr1, phr2, carry, code-fit, code-var) and the sealed
composition set (sha256 c9bc30a3...c307f57) remain
evaluation-only, byte-identical, with their Stage 1 labels.
Nothing in Stage 2 trains on, tunes against, or re-derives
anything from them beyond the Stage 1 scoring protocol.

## 2. Coverage: before and after

Stage 1 pool-trainable operations: 4 of 12 (DIGIT_AT,
PLACE_VALUE, ASSEMBLE, MISSING_PART). The widened corpus carries
mechanically labelled, execution-verified items for all 12:
DIGIT_AT, PLACE_VALUE, WORTH, ASSEMBLE, COMPOSE, MISSING_PART,
EXPAND, WORDS_TO_NUMBER, NUMBER_TO_WORDS, ADD_TEN, ROUND_TEN,
ADD. No operation remains unlabelled; if any family's labels
fail the execution verification, that family is reported as
uncovered instead of being silently dropped, and the corpus is
regenerated or the gap is named in the results.

## 3. Code changes (the plumbing the widening requires)

Confined to tools/controller/:

- stage2_gen.cor — the corpus generator of section 1.
- ctrl_lib.cor — label derivation extended for two generated
  families whose labels cannot be read off the Stage 1 rules
  (s2_words: the number-word phrase is carried in quotes in the
  prompt; s2_ten_shift: direction is carried in the item
  metadata). ctrl_op_trained now reports the Stage 2 coverage
  (all 12 operations trained); the code families remain OOV.
- controller.cor — the OP head becomes a 12-class head (class
  index = operation index); the binder gains argument assembly
  for the eight operations Stage 1 could not emit (WORTH,
  COMPOSE, EXPAND, WORDS_TO_NUMBER, NUMBER_TO_WORDS, ADD_TEN,
  ROUND_TEN, ADD); PLACE-head training labels are read from the
  derived labels for DIGIT_AT / PLACE_VALUE items and from the
  missing-place metadata for MISSING_PART items, as in Stage 1.

**Held identical to Stage 1:** the feature readout (xin layers
0-5 + xfin at promptlast / spanlast, 3584 features), softmax
logistic-regression heads, full-batch gradient descent at
lr 0.02, the L2 grid {1, 3, 10, 30} chosen by 5-fold pool CV
(seed 501001), final epochs OP/PLACE 1000 and NUM 500, CV epochs
400, and the tau rule (largest tau in {0.30..0.70} whose
out-of-fold coverage is >= 0.90). The committed trainer and the
artefact-producing settings are the same thing, and the results
must demonstrate it by a byte-identical rebuild (Stage 1
section 11 lesson).

## 4. Measurement protocol

Four systems, always in separate labelled columns, on every set:
oracle (label chains), deterministic router (the Stage 1 router,
unchanged — a comparator, never a fallback), learned hybrid
(Stage 2 heads; A2a primary, s2400 comparison), neural-only (the
frozen checkpoint's own generations; Stage 1 rows reused for the
sealed sets, measured fresh for the held-out set).

Sets: the sealed matrix (fit, gen, phr1, phr2, carry 60 each;
code-fit 15, code-var 16), the sealed composition set (60), and
the held-out variant set (240). Per set and system: OPERATION
SELECTION accuracy, ARGUMENT BINDING (joint, over all items, and
conditional on correct selection), FINAL CORRECTNESS, the
abstention pair (correct abstention / over-abstention, against
the Stage 2 coverage), Bleed marks, and the wrong-but-PROVEN
count — items whose executed claim reproduces (PROVEN) while the
selected operation or its arguments do not answer the question
asked. A PROVEN mark certifies the execution, not the choice
(Andrei's doctrine); wrong-but-PROVEN items are counted and
named, never folded into correctness.

## 5. Pre-registered bars (registered here, before any Stage 2 training or measuring)

- BAR-S2-LABELS: label verification by execution is 100% on the
  combined training corpus and on the held-out set (0 mismatches;
  code sets remain declared OOV).
- BAR-S2-PHR: learned hybrid (A2a) FINAL on phr1 > 10/60 and
  phr2 > 8/60 — beating both Stage 1 (0, 3) and the neural-only
  row (10, 8) on the same sets.
- BAR-S2-CANARY: learned hybrid FINAL fit >= 58/60 and
  gen >= 55/60 (the architecture phase's floors, unchanged).
- BAR-S2-HELDOUT: learned hybrid FINAL on the held-out variant
  set >= 120/240, with selection accuracy >= 0.55, and learned
  FINAL >= 3x the neural-only FINAL on the same set.
- BAR-S2-COMP: learned hybrid FINAL on the sealed composition
  set >= 6/60 (Stage 1: 0/60).
- BAR-S2-BLEED: CONTRADICTED = 0 on every set; wrong-but-PROVEN
  reported per set (no bar on its count — it is a named
  quantity, not a hidden one).
- BAR-S2-REPRO: retraining from the committed tree reproduces
  the artefact heads byte-identically.

No score, bar, or threshold changes after results arrive.

## 6. Predictions (Matei's, on record, to be graded in the results)

- phr1: 25-40/60. phr2: 20-35/60. (The phrasing families are now
  trained, but the sealed phrasings themselves were never seen;
  worth / words families transfer least.)
- Held-out variants: FINAL 55-70% (132-168/240), selection
  0.65-0.80 — bank-B templates share vocabulary with bank A, so
  this should be the strongest transfer surface.
- Composition: 5-15/60 — two-clause prompts remain far from any
  training form; a small nonzero score, not a breakthrough.
- fit 59-60, gen 54-58 (gen canary at risk if tau lands high).
- Code sets: the selector will still fire place-value operations
  on some code prompts (predict 4-10 wrong-but-PROVEN across the
  31 code items) — widened place-value training does not teach
  code abstention.

## 7. Boundaries

Everything EXPERIMENTAL; branch controller/stage2 from 4537deb;
main and the canonical lineage untouched; served s90163 and the
live preview untouched. Heavy runs one at a time through
modula-agent-run. Failure rule: if the bars fail, diagnose the
specific failure, preserve the checkpoint, and launch no
speculative Stage 3 — the report goes to Andrei.

## 8. The conversational consequence (to be completed in the results)

The conversational build live on cordon.modula.digital currently
routes arithmetic router-first, with the learned selector's
dissent logged. The Stage 2 results document must state, from
the evidence, what routing rule that build should adopt —
learned-first where proven, router where not, per-operation if
the evidence splits that way. This programme does not change
the live surface; the routing change is a separate step taken
on this evidence.
