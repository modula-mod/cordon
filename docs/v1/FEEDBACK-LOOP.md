# The Failure-Feedback Loop — Engine 4 design

Engines Programme, Engine 4 (rides along with the Planner,
Engine 2; its gate is taken with G2). Programme spec:
`ENGINES-PROGRAMME.md` (goal files), Engine 4 section. Substrate:
Controller Stage 1, `docs/v1/SYMBOLIC-CONTROLLER.md` — the learned
selector (OP / PLACE / NUM heads over a frozen checkpoint's state),
the binder (DECODED / EXTRACTED / DERIVED slots), the symbolic
executor, and the Bleed claim-check (reproduction bundle →
PROVEN / CONTRADICTED / NO-CLAIM). Everything here is
EXPERIMENTAL; the canonical lineage does not move; nothing goes
live. This document is committed before the engine's first build
commit, and its rules and bars are not adjusted after any
measurement exists.

## 1. Purpose

First-attempt selection will never be perfect. Stage 1's honest
failure modes are binding failure, execution-domain failure, and
abstention. The loop makes a *detected* failure informative: the
failure returns to the controller as structured input for one
bounded re-selection — a different operation or a different
binding, never a lowered standard (Andrei's Affect ruling,
generalised: a setback triggers another strategy, never weaker
evidence). A system that can only abstain wastes every near-miss;
a system that retries without discipline mints false claims. This
engine exists to measure which of those the loop actually is.

## 2. Where it sits

The loop wraps the Stage 1 learned cycle inside the evaluation
harness: select → bind → execute → Bleed-check. It consumes
failure signals from that cycle and, at most once per item, issues
a re-selection request to the same selector/binder machinery. It
is implemented as pure additions to `tools/controller/` (a new
section and the `evalfb` subcommand in `controller.cor`; Stage 1's
functions are not modified). The loop is a property of the learned
controller: the oracle never fails by construction, and the
router has no head distributions to re-select from, so neither
comparator is looped. Composition (the two-cycle path) is the
Planner's build surface in the parallel programme; the loop's
composition measurement is taken at integration with G2 and is
owed there — this build measures the sealed matrix (see §7).

## 3. Failure classes (signals consumed)

Classified from the first attempt's outcome, using Stage 1's own
machinery and definitions:

- **ABSTAIN** — the OP head's maximum class probability is below
  τ (the abstention is recorded with its probability). Items whose
  features are absent from the dump are recorded as NOFEAT and
  accounted with the abstentions, exactly as Stage 1's `eval`
  accounts them.
- **BINDFAIL** — the selected operation's binding failed (a span
  the binder needs is absent from the prompt).
- **EXECFAIL** — the bound selection was executed and the executor
  refused it (out of its verified domain: e.g. MISSING_PART with
  known part greater than the whole, WORTH with the digit absent).
- **CONTRADICTED** — the Bleed reproduction check disagreed with
  the executed claim. In Stage 1's harness the claimed text is the
  executor's own output, so this class is expected to be empty; it
  is handled identically to EXECFAIL and its count is reported.

A first attempt that executes and reproduces (PROVEN) produces
**no loop activity, ever** — whether or not its answer is correct.
A wrong-but-PROVEN first attempt raises no failure signal and is
invisible to the loop; that blindness is a stated limitation of
the mechanism, not a defect to be patched by inspecting expected
answers (the loop never sees an item's expected answer).

## 4. The loop (K = 1)

At most **one** re-selection per item. The retry bound K = 1 is
registered here, before measurement (the programme spec permits
K ≤ 3; the task brief for this engine fixes one bounded
re-selection).

**Excluded selection.** The failed (operation, arguments) pair may
not be retried. A retry must differ in operation or in binding.

**No relaxed standards.** A retry is a new selection under the
same rules as a first selection: an alternative operation is
admissible only if its OP-head probability is ≥ τ (τ is never
lowered for a retry); every retry executes as a full new cycle —
new execution, new bundle, new Bleed check; no value from the
failed cycle enters the retry's state (the premise rule).

**Retry construction** (one candidate, constructed once, executed
once; the loop does not enumerate candidates by testing them
against the executor or the expected answer):

- On **EXECFAIL** or **CONTRADICTED**, candidates are:
  - *Family A — same operation, alternative binding.*
    For each NUM-decoded span slot the operation's binder uses,
    the slot's runner-up decoding: the value v ≠ decoded value
    maximising P_tens(v/10) · P_ones(v mod 10) under that slot's
    NUM heads, scored by that product. If the operation takes a
    place (DIGIT_AT, PLACE_VALUE), the flipped place is a
    candidate, scored by the PLACE head's probability for the
    other class. The DERIVED groups-of-ten scaling for
    MISSING_PART applies to a forced span-1 decoding exactly as
    the standard binder applies it to the argmax decoding.
  - *Family B — alternative operation.* Any other OP class with
    probability ≥ τ, bound by the standard binder with argmax
    decodings; a class whose binding cannot be constructed is not
    a candidate. Scored by its OP probability.
  - The single highest-scored constructed candidate is the retry;
    ties break to Family A over Family B, then to the lower span
    slot. If no candidate exists, there is no retry.
- On **BINDFAIL**, only Family B is attempted (the failed
  operation's own binding cannot be repaired — the span is
  absent). With τ = 0.7 in both Stage 1 head sets, a second class
  at probability ≥ τ cannot exist alongside the selected one, so
  in practice a bind failure ends the item; the rule is stated
  generally so it remains correct for any future τ.
- On **ABSTAIN** (or NOFEAT), there is **no retry, ever**:
  re-selecting below τ would relax the abstention threshold,
  which this engine is forbidden to do. The item ends as a
  first-attempt abstention.

**Termination.** After the single retry — whatever its outcome —
the item is finished. A retry that fails execution, is
contradicted, or cannot be constructed ends as NO-CLAIM, recorded
as a *loop-exhausted abstention*, distinguishable in the metrics
from a first-attempt abstention. The loop never converts NO-CLAIM
into a guess: exhaustion is an abstention, stated as one.

## 5. Metrics

Per sealed set, learned mode, first attempt vs with-loop, with
Stage 1's definitions for all first-attempt quantities (the
`evalfb` output rows carry Stage 1's per-item columns for the
first attempt, so the no-loop baseline can be diffed item-for-item
against Stage 1's recorded rows):

- FINAL CORRECTNESS, without and with the loop (the gate metric).
- Failures by class (ABSTAIN / NOFEAT / BINDFAIL / EXECFAIL /
  CONTRADICTED).
- Retries attempted; retry-count distribution (0 or 1 by
  construction).
- **Recovery rate**: first-attempt failures ending in a correct
  PROVEN answer within the retry.
- **Recovered-wrong**: failures whose retry produced a PROVEN
  claim with a wrong answer — the retry converted an honest
  NO-CLAIM into a false claim. This does not change the
  correctness count; it is reported because the system's honesty
  is a design constraint, not a metric to trade.
- **Still-failed**: failures whose retry did not produce a claim.
- Loop-exhausted abstentions, reported separately from
  first-attempt abstentions and from over-abstention (Stage 1
  §13 definitions for the latter two).
- **Harm**: first-attempt final-correct items whose with-loop
  outcome differs in any way. Structurally impossible by §3 (the
  loop never fires on a PROVEN first attempt) and measured anyway,
  asserted per item.

## 6. The gate (registered before measurement)

From the programme spec, Engine 4 acceptance evidence, carried
unchanged: **recovery rate > 0 with harm = 0, and FINAL
CORRECTNESS with the loop ≥ without it on every set, with at
least one set strictly improved.** If no set improves, the gate
fails and the recommendation is to **remove** the loop, not tune
it. Registered additionally, here, before any measurement: if
recovered-wrong exceeds recovered-correct across the matrix, the
recommendation is REMOVE even if the correctness gate passes —
a loop that mints more false claims than true recoveries is a
net harm to the system's honesty, which outranks a correctness
tick.

## 7. Sets, heads, artefacts

- Sets: Stage 1's sealed matrix — fit, gen, phr1, phr2, carry
  (60 each), code-fit, code-var (declared OOV) — from
  `/root/mind-runs/repr/` and the atomic sets, with Stage 1's
  derived labels (`/root/cordon-diagnosis/runs/ctrl/labels/`).
- Heads: Stage 1's trained selector heads, a2a primary, s2400
  comparison (`/root/cordon-diagnosis/runs/ctrl/heads/`; both
  carry τ = 0.7), over Stage 1's activation dumps
  (`/root/cordon-diagnosis/runs/ctrl/dumps/`). The selector is
  not retrained; no quantity is computed from sealed data.
- Divergence from Stage 1, recorded: at this engine's clone tip
  (5c8ac39), Stage 1's results document is not yet committed,
  though its run artefacts (dumps, heads, labels, per-item rows)
  exist and are used here. If Stage 1's published numbers differ
  from its artefacts at this tip, the sealed-set measurement is
  re-taken at integration. The composition sets are measured at
  integration with the Planner's gate G2 (§2).

## 8. Non-goals

No retry relaxes a threshold, widens an executor domain, or
reclassifies a Bleed mark. No unbounded or confidence-escalating
loops. No new items are authored; no training material changes;
the pool-only hygiene is untouched. The loop does not consult the
router or the oracle at runtime — they remain measured
comparators, never fallbacks (the governing sentence of the
Hybrid Reasoning mission: the model directs the reasoning; the
runtime never silently substitutes its own answer).
