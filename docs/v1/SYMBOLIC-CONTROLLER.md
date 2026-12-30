# The Learned Symbolic Controller — Stage 1 design

Cordon One — Hybrid Reasoning. Andrei's directive of 2026-12-30
20:41, decision to proceed 2026-12-30 22:21, mission update
"Cordon One — Hybrid Reasoning" 2026-12-30 22:24. This document is
the Stage 1 protocol: committed before any part of the system is
built or measured. It is the precise build-out of the handover
recorded in `docs/v1/ARCHPHASE-A2A-RESULTS.md` §7.5. Everything
built under it is EXPERIMENTAL; the canonical lineage does not move
(s2400); nothing here is a serving candidate and nothing goes live.

## 1. Why this system exists

The Model Architecture Phase closed with a four-sided result
(objective C1, input B1 — inconclusive, state B2, geometry A2a):
the operand pair is held in a highly decodable form in the model's
state (A2a S readout: tens 1.000, value 0.72–0.84 at numlast), the
tens variable factorises in-window in every conclusive arm, and
behavioural transfer never moved (phrasing stayed in the 3–10/60
band in all four arms). The binding constraint, stated by the
phase's own verdicts, is **question-conditioned selection of which
place to read at the decision position**: at promptlast the readout
is near-perfect when a question asks a place's value (tens
0.90–0.97) and defaults to the ones digit when it asks which digit
sits in a place (tens 0.37). The information is present; the
*selection* is what the end-to-end objective never learned to do
reliably.

The controller changes the network's job. Instead of generating the
answer, the network **selects an operation and binds its
arguments**; the selected operation then executes symbolically,
exactly, against explicit state. Selection becomes a small,
directly trained, directly measured task — the one task the phase
showed the representation can support but the generative objective
does not teach.

## 2. Architecture — four stages

1. **Neural core — interpret and select.** A learned selector reads
   the frozen checkpoint's internal state for a question and emits
   (a) an operation from the vocabulary of §3 and (b) its bound
   arguments. The checkpoint itself is never modified by Stage 1.
2. **Symbolic state.** A small exact register file: operand slots
   holding numbers in digit-array form (never floats), a phrase
   slot for number words, and a result register R. Every value in
   symbolic state is exact by construction. An operation's result
   lands in R and can serve as the next operation's operand — the
   composition mechanism (§8).
3. **AKI — execute and verify.** The selected operation executes
   through the estate's exact-execution role: named, fixed
   procedures over digit arrays (column-wise where the operation is
   columnar, e.g. ADD carries explicitly), each independently
   verified op by op (§6) before any system measurement is taken.
   Stage 1's executor is a fixed operation library — deliberately
   narrower than the preview's free-form code execution
   (`one_exec_aki`), because the measurement target is selection,
   and a fixed library makes execution accuracy separately and
   exhaustively measurable. The contract is the AKI contract: the
   network chooses; the executor executes exactly; the answer comes
   from execution, never from the network's generation.
4. **Bleed — check the claim before it reaches the user.** The
   hybrid's output is a claim: "the answer is X", shipped with a
   reproduction bundle — the selected operation, its bound
   arguments, the executed result, the rendering, the checker
   identity/version, sealed by a bundle hash (the bundle discipline
   of `tools/bleed`). The claim-check re-derives the verdict from
   the bundle alone: re-execute the operation on the preserved
   arguments from a fresh symbolic state, re-render, compare.
   - Reproduction agrees → the claim is **PROVEN**, earned by the
     AKI-execution introduction form (a registered PROVEN
     introduction form, `docs/v1/EPISTEMIC-LANGUAGE-DESIGN.md` §2)
     and carried by Bleed reproduction.
   - Reproduction disagrees → **CONTRADICTED**; the claim is
     known-false and may never be emitted. In Stage 1 any
     CONTRADICTED is a defect in execution or rendering and stops
     the line until explained.
   - No executable bundle exists (the selector abstained, or the
     item is out of vocabulary) → **no claim is made**. The system
     refuses rather than states; the harness records NO-CLAIM.
     A selection the system cannot execute is never a candidate
     for PROVEN.
   Stage 1 wires this claim-check onto every hybrid output inside
   the evaluation harness and reports the marks' distribution per
   set. Serving integration is out of scope.

## 3. Operation vocabulary

Derived from the item structures of the frozen pool and the sealed
sets — every family in the material maps to exactly one operation.
Twelve operations:

| op | signature → result | families |
|---|---|---|
| DIGIT_AT | (N, place) → digit at place | pv_l1_digit_at; phr_howmany; ph2_trade (place = 1) |
| PLACE_VALUE | (N, place) → digit × 10^place | pv_l1_digit_value; ph2_first_digit (place from ordinal: first = top place, last = 0) |
| WORTH | (N, D) → value of digit D in N | phr_worth |
| ASSEMBLE | (a, b) → a + b, a the tens part | pv_l1_assemble |
| COMPOSE | (t, o) → 10t + o | phr_compose |
| MISSING_PART | (N, known) → N − known | pv_l1_parts_missing; ph2_left_over (known = groups × 10) |
| EXPAND | (N) → (tens part, ones part), rendered "T + O" | phr_expand |
| WORDS_TO_NUMBER | (phrase) → N | phr_words |
| NUMBER_TO_WORDS | (N) → phrase | ph2_spell |
| ADD_TEN | (N, dir) → N + 10·dir | ph2_ten_more |
| ROUND_TEN | (N) → nearest ten | ph2_round |
| ADD | (A, B) → A + B, column-wise with explicit carry | carry_l1_col |

Numbers are two-digit throughout the material (operands ≤ 99;
ADD results ≤ 198). Any operand outside the digit-array domain the
executor is verified on is out of vocabulary by construction.

**Out of vocabulary, declared:** the code sets (code-fit, code-var)
have no operation in this vocabulary. The hybrid declares OOV on
every code item and makes no claim. An honest OOV is a result; a
silent guess is a design failure.

**Pool-trainable classes.** The training pool (§5) contains four
families, so the learned selector of §4 receives training signal
for exactly four op classes: DIGIT_AT, PLACE_VALUE, ASSEMBLE,
MISSING_PART. The remaining eight classes exist in the vocabulary,
are implemented symbolically, are execution-verified, and are
covered by the oracle and the router — but the Stage 1 learned
selector has never been trained to emit them. This is a known,
registered coverage limit of Stage 1, not a surprise to be
discovered in the results: the phrasing sets' covered families
(howmany, trade, left_over, first_digit) are exactly the families
whose operations the pool teaches, and the uncovered families
(worth, compose, expand, words, spell, ten_more, round) measure
what the selector does when the operation itself was never trained
— with the abstention mechanism of §4 as the honest failure mode.
Whether the selector's training material may widen beyond the pv
pool (e.g. to the atomic training sets the base checkpoint itself
was trained on) is a Stage 2 question for Andrei; Stage 1 does not
take it.

## 4. The selector (v1)

**State readout.** The selector reads activation dumps from a
frozen checkpoint, taken with a teacher-forced forward pass over
the prompt: the residual-stream layer inputs (xin, layers 0–5)
plus the final-norm output (xfin) at two kinds of position —
**promptlast** (the last prompt token; the answer-decision
position) and **spanlast** (the last token of each digit span in
the prompt; spans are maximal runs of digit tokens — numbers are
digit-per-token in this tokenizer). Features are the concatenation
of the seven 512-wide vectors at a position (3,584 features),
standardised by the training pool's per-feature mean/std.

**Checkpoint choice (registered in advance).** Primary: the **A2a
checkpoint** — the phase's strongest decision-position state
(promptlast tens 0.741 vs s2400's 0.389; S tens 1.000 at numlast) —
the state most likely to support selection, and therefore the
fairest test of the controller idea. Comparison: **s2400**, the
canonical base every arm derives from. Both are run under the
identical protocol; the headline is A2a, named here before any
measurement so the comparison cannot be cherry-picked afterwards.

**Heads.** All heads are softmax logistic regressions (full-batch
gradient descent, f64, deterministic zero init), trained on the
pool only:
- **OP head** — promptlast features → op class, trained on the
  pool's four classes.
- **PLACE head** — promptlast features → {ones, tens}, trained on
  pool items whose structure names a place (digit_at, digit_value,
  parts_missing; label from the item metadata).
- **NUM heads** — per span slot (span0, span1): tens-digit and
  ones-digit classifiers over spanlast features, trained on every
  pool span (the span's literal value is the label — the pool's own
  structure). A span's decoded value is 10·tens + ones.

**Regularisation and abstention (pool-only, pre-registered).** The
L2 strength is chosen from the grid {1, 3, 10, 30} by 5-fold
cross-validation on the pool (seed 501001; ties break to the
larger L2). The OP head abstains when its maximum class
probability is below τ, where τ is the largest value in
{0.30, 0.40, 0.50, 0.60, 0.70} whose pool-CV coverage (fraction of
items not abstained) is ≥ 0.90, or 0.30 if none qualifies. No
quantity in this paragraph is computed from sealed data.

**The binder** assembles (operation, arguments) from head outputs
plus symbolic slots. Each argument slot is one of:
- **DECODED** — read from neural state by a head: the principal
  number N = NUM(span0); a second number = NUM(span1); place =
  PLACE head; WORTH's D = NUM(span1) (the standalone digit span in
  worth prompts).
- **EXTRACTED** — read from the prompt text by the symbolic layer,
  exactly: the number-word phrase for WORDS_TO_NUMBER; the
  direction word for ADD_TEN ("more"/"less").
- **DERIVED** — computed symbolically from bound arguments:
  WORTH's place (the position of D among N's digits);
  MISSING_PART's known part for the groups-of-ten form
  (span1 × 10 when the prompt carries that equation form).
Per operation, the binder is: DIGIT_AT (N decoded, place decoded);
PLACE_VALUE (N decoded, place decoded); WORTH (N, D decoded);
ASSEMBLE (span0, span1 decoded as full values); COMPOSE (span0,
span1 decoded); MISSING_PART (N decoded; known decoded, with the
DERIVED scaling for the groups form); EXPAND (N decoded);
WORDS_TO_NUMBER (phrase extracted); NUMBER_TO_WORDS (N decoded);
ADD_TEN (N decoded, dir extracted); ROUND_TEN (N decoded);
ADD (span0, span1 decoded). If an operation needs a span the
prompt does not contain, binding fails and the item is recorded
as a binding failure (no claim).

## 5. Data and training hygiene

- **Training pool:** `/root/mind-runs/repr/train-r0.tsv` — the
  frozen 180-item pv pool the architecture phase used. The
  selector trains on this pool and on activation dumps of this
  pool only.
- **Sealed evaluation sets:** fit, gen, phr1, phr2 (60 items each)
  and carry (60) in `/root/mind-runs/repr/`, code-fit / code-var in
  `/root/cordon-diagnosis/runs/atomic/sets/`. Sealed items **and
  their derived labels are evaluation-only**: never trained on,
  never tuned against, never used to select a threshold, a
  hyperparameter, or a checkpoint. The benchmark derivation (§6)
  produces sealed labels for scoring only.
- No new items are authored anywhere in Stage 1 (standing dataset
  stop order). Labels are metadata derived from existing items'
  structures.

## 6. The selection benchmark

For every item in the pool and the sealed sets, the benchmark
derives a label — (operation, arguments) — mechanically from the
item's family, its metadata field, and its prompt structure, by
rules written once from the family templates (the same derivation
produces the router's and oracle's inputs; the learned selector
never sees sealed labels). **Verification is programmatic and
total:** executing the labelled operation on the labelled
arguments, through the §2 executor, must reproduce the item's
sealed expected answer (after the operation's rendering rule).
Every item is checked; the derivation is accepted only at 100%
reproduction per set, with any exception investigated as a
derivation, rendering, or item defect and reported by name —
never silently absorbed.

Rendering rules (part of the executor, verified by the same
check): numeric results render as decimal integers; EXPAND renders
"T + O" (tens part, " + ", ones digit); NUMBER_TO_WORDS renders
the estate's word forms (units and tens tables, hyphenated
compounds, e.g. "twenty-six"); WORDS_TO_NUMBER parses exactly
those forms.

## 7. Comparators

All four systems are measured on the same sealed sets:

- **LEARNED** — the §4 selector (A2a state primary; s2400 state
  reported alongside).
- **ORACLE** — the verified benchmark labels fed to the same
  symbolic execution and rendering. The ceiling: it isolates
  execution and rendering from selection, so any oracle miss is
  an execution/rendering defect by construction.
- **ROUTER** — a deterministic selector over surface features: an
  ordered list of prompt-pattern rules (documented in the tool,
  written from the family surface forms), with argument binding
  by symbolic extraction. No learning. The router is the
  non-learned control: what the learned selector must beat, on the
  families where both can play, to justify being learned. Caveat,
  registered in advance: the sealed sets are template-generated,
  so a template-matched router is expected to be strong; the
  router's score measures the templates' regularity as much as
  the task's difficulty, and the verdict will say so.
- **NEURAL-ONLY** — the architecture phase's behavioural scores
  (A2a row: fit 60, gen 56, phr1 10, phr2 8, carry 0, code 0/15,
  0/16; C1/B2 rows cited for context). No new neural runs.

## 8. Composition

The milestone this programme is aimed at is "reliably answering
unfamiliar questions and composing operations". The mechanism is
specified here: symbolic state's result register R holds an
operation's exact result; a second selection cycle reads the
question with R available as an operand slot, so a two-operation
question is answered by select → execute → select-with-R →
execute, each execution Bleed-checked before the next selection
may use its result as a premise (a TESTING or unexecuted value may
not parent a PROVEN claim — the premise rule).

Stage 1 tests composition **where the sealed material supports
it**. The benchmark derivation (§6) audits every sealed item for
two-operation structure. If the sealed sets contain no genuinely
two-step items, Stage 1 measures what exists and reports
composition as a **NAMED GAP** for Andrei's decision — closing it
needs a composition-bearing evaluation set, and authoring one is
outside Stage 1's authority under the dataset stop order. No items
are authored to fill the gap.

## 9. Measurements

Named as Andrei named them, reported per set (fit, gen, phr1,
phr2, carry; code reported as OOV declarations) and per family,
for the learned selector, the oracle, and the router; FINAL
CORRECTNESS additionally for neural-only:

- **OPERATION SELECTION accuracy** — the selected operation equals
  the labelled operation. Abstention counts as incorrect;
  coverage (fraction not abstained) is reported beside it.
- **ARGUMENT BINDING accuracy** — per-slot accuracy for each
  argument slot, and joint binding accuracy (all slots of the
  labelled operation correct), reported both over all items and
  conditional on correct operation selection.
- **FINAL CORRECTNESS** — the executed, rendered answer equals
  the item's sealed expected answer. For the hybrid this is
  end-to-end: selection, binding, execution, rendering.
- **EXECUTION ACCURACY** — measured independently of all of the
  above, per operation, on generated operand cases (§10, M3).
- **BLEED MARKS** — the distribution of PROVEN / CONTRADICTED /
  NO-CLAIM over the learned hybrid's outputs, per set (oracle
  marks reported for reference).

Neural-only and hybrid scores are always reported in separate,
clearly labelled columns. A hybrid score is evidence about the
*system*; it is never evidence about the neural model's own
competence, and no Stage 1 text may present it as such.

## 10. Pre-registered bars

Registered before any measurement; the verdict is written against
exactly these.

- **BAR-EXEC.** Every operation at 100.0% execution accuracy on
  its generated-case harness (exhaustive over the two-digit
  operand domain where finite — ADD is 100 × 100 = 10,000 cases;
  no operation runs fewer than 10,000 cases). Any miss is a
  defect: fixed and re-verified before system measurements are
  reported.
- **BAR-ORACLE.** Oracle FINAL CORRECTNESS = 100% on fit, gen,
  phr1, phr2, carry. Any miss is a derivation, rendering, or item
  defect, investigated and reported by name.
- **BAR-COVERED.** On sealed families whose operation class is
  pool-trainable, learned joint selection (operation + binding)
  ≥ 70% within each set's covered subset, and learned FINAL
  CORRECTNESS on covered families ≥ 3× the A2a neural-only rate
  on the same items.
- **BAR-HYBRID.** Learned hybrid FINAL CORRECTNESS beats the A2a
  neural-only row on phr1 (> 10/60) and phr2 (> 8/60), with fit
  ≥ 58/60 and gen ≥ 55/60 (the phase's canary floors).
- **BAR-ROUTER.** On covered families, learned joint selection
  exceeds the router's. If the router matches or beats the learned
  selector on covered families, the verdict states plainly that
  the learned selector is not yet justified over rules on this
  material.
- **BAR-BLEED.** 100% of claim-carrying hybrid outputs reproduce
  to PROVEN; any CONTRADICTED is a defect, investigated before
  the results are reported.

## 11. Milestones

- **M1** — this design, committed.
- **M2** — selection benchmark: labels derived for pool + sealed
  sets, verified by execution at 100% reproduction (§6); the
  composition audit of §8 reported from the same derivation.
- **M3** — symbolic executor in Cordon (`tools/controller/`),
  execution accuracy per BAR-EXEC.
- **M4** — activation dumps (A2a + s2400) for pool + sealed sets.
- **M5** — selector v1 trained on the pool only; OPERATION
  SELECTION and ARGUMENT BINDING measured per §9.
- **M6** — hybrid, oracle, router measured on the sealed matrix;
  Bleed claim-check marks; results document committed
  (`docs/v1/SYMBOLIC-CONTROLLER-S1-RESULTS.md`).
- **M7** — compliance gate green on the final tree
  (`COMPLIANCE: PASS`); the full suite is not re-run for Stage 1
  (no compiler or runtime change), the gate is.

## 12. Boundaries

Everything EXPERIMENTAL; lineage stays s2400; main untouched;
nothing live (the served preview is not modified; the claim-check
runs inside the evaluation harness only). All Stage 1 code is
Cordon, in-tree (`tools/controller/`); no foreign implementation
files are introduced anywhere. Suites and heavy runs go through
`modula-agent-run`, one at a time. If any part of this design is
found to require new authored items or a dataset change, work
stops there and the requirement is reported, not improvised.

## 13. Mission addendum — "Cordon One: The Intelligence Breakthrough"

Added 2026-12-30 22:33 GMT, after M1, before any building. Andrei's
governing mission for this programme supersedes and extends the
brief above; where it extends, this addendum governs.

**Pipeline, as governed.** Neural controller (selects the
operation, binds the arguments) → symbolic state → AKI
(deterministic execution in its sandbox) → Bleed (verifies claims
against execution evidence). Nodus and Pandora supply private
memory and shared knowledge *within their existing boundaries*
(Pandora read-only as today; Nodus per-conversation as today;
nothing merged). Governing sentence: **"The model must learn to
direct the reasoning, not merely have the runtime solve questions
on its behalf."** The learned component does the selecting; the
runtime never silently substitutes its own answer. (The router of
§7 is a *measured comparator*, never a fallback in the hybrid
path: a hybrid answer exists only where the learned selector
selected.)

**Composition — resolved.** §8's named-gap fallback is replaced:
Andrei authorises a **separately sealed composition evaluation
set**, procedurally generated from the operation vocabulary,
sealed (hash recorded in the results document) before any
evaluation uses it, evaluation-only forever — its labels never
enter training, and no score changes after results arrive. The
training-pool-only rule for the selector stands untouched. The set
(60 items) is built from two-clause templates whose second
operation consumes the first operation's result through symbolic
state's R register; each item stores its operation chain and a
follow-up question template (with an R placeholder) fixed at seal
time, so the learned system is measured on both of its selections:
cycle 1 on the composed question, cycle 2 on the follow-up with
the executed R substituted. Composition measurements: per-step
OPERATION SELECTION and ARGUMENT BINDING, end-to-end FINAL
CORRECTNESS, reported for learned (two-cycle), oracle (label
chains), and router systems separately.

**Abstention metrics.** FINAL CORRECTNESS reporting adds **correct
abstention** (abstaining/OOV where the labelled operation is
outside the selector's trained classes or genuinely unanswerable)
and **over-abstention** (abstaining where the labelled operation
is inside the trained classes), per set. An abstention on a
covered item is a failure of nerve, counted and named; an
abstention on an uncovered item is the honest outcome the design
intends.

**Usable artefact.** Stage 1 additionally delivers an **isolated
interactive hybrid checkpoint**: a standalone runnable artefact in
the estate (run directory, not wired into the live preview, no
deployment, no promotion) that takes an arbitrary question and
shows the selected operation, the bound arguments, the execution
result, and the Bleed evidence behind the answer. At least 20
unedited conversations are captured by actually driving it —
successes, failures, rephrased questions, unknowns — with no
scripted or substituted outputs; the transcript is a deliverable
preserved with the run artefacts.

**Final report.** The Stage 1 results document
(`docs/v1/SYMBOLIC-CONTROLLER-S1-RESULTS.md`) is the programme's
one evidence-backed report: the working demonstration and raw
answers; neural-only versus hybrid scores; model size, serving
RAM, throughput and latency; a comparison with the served
checkpoint s90163 (its scores on these same sets, measured, plus
its recorded serving figures); every remaining limitation; the
exact candidate hash (base checkpoint manifest + selector heads
hash); and a clear release recommendation — words only. The
release hold is in force; nothing is promoted or deployed by
Stage 1.

**Failure rule.** If Stage 1 fails its bars, the results document
diagnoses the specific failure, the checkpoint is preserved, and
the programme stops — no speculative successor training is
launched on the back of a failure.

**Identity constraints (standing).** Everything native in Cordon;
no imported models or external inference engines; FP32 training
with the estate's verified INT8 serving as the baseline; no
compression experiments, architecture detours, or additional
infrastructure programmes; frozen evaluation sets and canonical
lineage preserved; autonomy remains disabled.
