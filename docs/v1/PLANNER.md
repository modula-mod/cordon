# The Planner — Engine 2 design (composition)

Engines Programme, Engine 2. Approved by Andrei 2026-12-30 22:56
("Do them"), parallel-build go 23:00 ("Go them all"). Branch
`engines/planner`, base `cordon-one/first-useful` at `55285ea`
(Stage 1 tools commit). Everything here is EXPERIMENTAL; the
canonical lineage does not move (s2400); nothing goes live.

Companion documents: `docs/v1/SYMBOLIC-CONTROLLER.md` (the Stage 1
design this engine generalises, especially section 8 and the
section 13 addendum) and
`~/workspace/goals/cordon-artificial-programming-a-g-i/files/ENGINES-PROGRAMME.md`
(Engine 2: purpose, interfaces, gate G2, pre-registered bars,
non-goals). This document is the engine's own design commit,
written before its first build commit, per programme rule 3.

## 1. The gap this engine answers

Stage 1 composes exactly two operations through the single result
register R, by a fixed mechanism: cycle 1 selects on the *whole
composed prompt*, cycle 2 selects on a follow-up template stored
in the sealed set with the executed R substituted. Measured on the
sealed two-step set (60 items, sha256 c9bc30a3..., Stage 1's run
artefacts, reproduced before use — see the results document):

- oracle chains: 60/60 final.
- router two-cycle: 30/60 final.
- **learned two-cycle: 0/60 final** (cycle-1 operation selection
  4/60, cycle-1 binding 2/60, cycle-2 selection 5/60).

The learned failure is located, not diffuse: the selector was
trained on single-operation prompts, and cycle 1 shows it the
two-question composed prompt, whose promptlast state is dominated
by the second clause. The information the selector needs is in
the first clause; the fixed mechanism never lets it look at that
clause alone. And when a cycle does fail — abstention, binding
failure, an execution-domain error — the fixed mechanism has no
recovery: the item is simply lost.

The Planner is the layer that turns this into planned, verified
multi-step reasoning: decompose first, select per subgoal, verify
every step before its result may be used, and backtrack when a
step fails.

## 2. What the Planner is

A **symbolic controller over the learned selector**. There are no
learned planner weights in v1 (programme non-goal): decomposition,
reference resolution, the register discipline, and the search are
exact symbolic procedures; the only learned component is Stage 1's
selector itself (OP / PLACE / NUM heads over the frozen A2a
checkpoint's state, snapshot sha256 d66a495c... — trained on the
pv pool only, exactly as Stage 1 trained it; the Planner trains
nothing).

### 2.1 Decomposition grammar

The request text (no `User:`/`Assistant:` wrapper) is split into
clauses at sentence terminators (`.`, `?`, `!` — terminator kept).
Clauses are then processed in order:

1. **Drop** pure register-declaration clauses: a clause starting
   `Take that` and ending `as a total.` declares that the latest
   result is the working total; it asks nothing and is not a step.
2. **Rewrite** blank-equation references: a clause of the form
   `The total is a blank plus ...`, `The result is a blank plus
   ...`, or `That digit is a blank plus ...` is rewritten to the
   canonical equation form `{R} = ___ + ...`.
3. **Classify**:
   - a clause containing `___` **starts a step** (equation step);
   - a question clause (ends `?`) **starts a step**, except a
     question containing `blank` that immediately follows an
     equation step with no question yet — it **joins** that step;
   - a clause starting `A number has`, `Round `, `Spell `,
     `Write `, or `Compute ` **starts a step**;
   - any other clause is **context** and attaches to the next
     step.
4. Steps are the resulting groups, in order. The step count is
   the plan length, reported against the labelled chain length
   (plan-length accuracy).

This grammar decomposes all ten Stage 1 composition templates
(G1–G10) to exactly two steps, and the ten three-step templates
of section 5 to exactly three. It is a surface grammar, stated
here in full; where it fails, the failure is a plan-shape failure
and is classified as one (section 6).

### 2.2 Reference resolution

Within a step after the first, anaphoric references are replaced
by the value of the **latest PROVEN register** (section 2.3),
using these phrase rules, applied longest-first:

`{R}` (literal) · `the number you get` (value inlined after
"the number") · `the missing number` · `that digit` ·
`that value` · `of the result` · `in the result` · `the result` ·
`than the number` · `Spell the number` (value appended) ·
`the total` (in the rewritten equation form only, via rule 2).

The substituted text is what the selector sees; the trace records
both the raw clause and the substituted step prompt for every
step. No value enters a step prompt except through this
substitution from a PROVEN register — that is the premise rule,
enforced at the only place it can be broken.

### 2.3 Named registers and the premise rule

Symbolic state is a register file. Register `S<k>` (k = step
index) holds: value, rendered text, the producing (operation,
arguments, phrase), the step's Bleed bundle, and its mark.
A register is **committed only when the step's claim reproduces
to PROVEN** under `ctrl_bleed_check` (re-execution from the
bundle alone). Step prompts read register values only through
the substitution of section 2.2, which refuses any register
whose mark is not PROVEN. The final claim's evidence is the
whole chain of step bundles.

Premise-rule violations are *counted*, not assumed away: after
each item, the harness audits the trace — every consumed register
value must trace to a PROVEN step bundle earlier in the same
trace, and every step bundle is re-checked. Any discrepancy
increments the violation counter. The gate requires the counter
to be **0** across all runs; a nonzero count is a defect that
stops the line, not a score.

### 2.4 Step candidates and bounded backtracking search

Per step, one teacher-forced forward over the step prompt yields
the OP head's full class distribution. Candidates are the four
trained classes in descending probability order, each bound by
the Stage 1 binder branches parameterised by class (span decoding
by the NUM heads, place by the PLACE head, the groups-of-ten
DERIVED scaling for MISSING_PART — identical rules to
`ctrl_predict_live`, with the class given rather than argmaxed).

A candidate is **accepted** iff it binds, executes
(`ctrl_exec` ok), and its claim Bleed-checks PROVEN. The search
is depth-first over steps: if every candidate at step k fails,
the search backtracks to step k-1's next candidate (whose
different result re-derives step k's prompt through section
2.2). A per-item forward budget (24) bounds the search;
exhaustion is a plan failure, classified per section 6.

Two honesty constraints, registered in advance:

- The search can only detect *hard* failures — abstention,
  binding failure, execution-domain failure, a CONTRADICTED
  step. A wrong-but-executable selection is undetectable without
  an oracle and is **not** searched against; if the first
  accepted candidate at each step completes the plan, that plan
  is the answer, right or wrong. The Planner claims recovery
  from failure, not immunity to error.
- Stage 1's abstention rule (argmax probability below tau =
  abstain) is the **first attempt**. In the Planner, a
  tau-abstention is a failed first attempt and the search
  proceeds to the remaining classes (the Failure-Feedback
  pattern: re-selection, never re-judgement — tau itself is not
  relaxed, and no mark is ever upgraded). Every item's trace
  records whether its winning path's first step began from an
  above-tau selection, so first-attempt and recovered results
  are never conflated in the report.

### 2.5 Modes measured

- **planner** — decomposition + search (the engine).
- **planner-greedy** — decomposition only: argmax class,
  tau-respecting, no backtracking. The ablation that separates
  the decomposition gain from the search gain.
- **fixed** — Stage 1's mechanism generalised to N cycles:
  cycle 1 on the whole prompt, later cycles on the set's stored
  follow-up templates. On the two-step set this is Stage 1's
  evalcomp itself (their artefact is the record; reproduction
  is a pre-flight check, not a re-measurement).
- **oracle** — labelled chains executed directly.
- **router** — `ctrl_route` per cycle on the follow-up templates
  (Stage 1's comparator construction).
- **neural-only** — the frozen A2a checkpoint's free generation
  on the raw composed prompts, scored by the estate's standard
  behavioural probe (`probea2a`). Reported in its own column,
  never merged with hybrid scores.

Amendment, recorded before any build commit (2026-12-30): the
step-start prefixes in 2.1 also include `Compute ` (the ADD
family's surface), and the substitution rules in 2.2 also
include `the number you get`. Both were settled while aligning
the three-step templates of section 5 with the pool's recorded
surfaces; no bar, set, or boundary changed.

## 3. Interfaces

- *Consumes:* Stage 1's verified operation library and executor
  (`tools/controller/ctrl_lib.cor` — the Engine 1 registry does
  not exist yet; the Planner consumes the library the registry
  will qualify, and the registry dependency is recorded as an
  integration point, not silently assumed); Stage 1's selector
  heads (snapshot, section 2); the frozen A2a checkpoint for
  live forwards; sealed composition sets (section 5).
- *Provides to AKI:* one (operation, arguments) at a time, in
  plan order — the Planner never executes anything itself.
- *Provides to the controller:* each step's subgoal prompt
  (section 2.1–2.2) as the selection context.
- *Provides to Bleed:* the per-step claim chain (section 2.3);
  the final claim carries the whole chain.
- *Boundary:* Nodus and Pandora are not consulted mid-plan. A
  plan step is an operation execution or it does not happen.

## 4. Divergence from Stage 1's implementation, noted

Stage 1's committed `evalcomp` scores oracle cycle-2 binding by
comparing the label's `-999` sentinel directly against the
executed register value, so oracle binding is undercounted
wherever a chain consumes R in the a1 slot. (Stage 1's current
run artefacts show oracle binding at 60/60, so their working
copy appears to fix this; the committed source at 55285ea does
not.) The Planner's binding accounting is sentinel-aware: a
labelled `-999` slot is correct iff the consumed value equals
the producing register's executed value. This affects a
diagnostic metric only; final correctness is unaffected.

## 5. Sets

- **Two-step (regression floor):** Stage 1's sealed composition
  set, 60 items, templates G1–G10, sha256
  `c9bc30a3cddaf34b6adc485ad489575c86f546ee671be9dd09c2572e5c307f57`
  (verified against Stage 1's seal record before use).
  Evaluation-only, as sealed.
- **Three-step (built for this engine):** 60 items, ten
  templates T1–T10 (six instances each), procedurally generated
  from the operation vocabulary with LCG seed 501002
  (deterministic; regeneration reproduces the identical file).
  Chains (op of step 1 -> step 2 -> step 3; each step consumes
  the previous result):
  - T1 ASSEMBLE -> PLACE_VALUE tens -> ASSEMBLE (covered)
  - T2 DIGIT_AT tens -> ASSEMBLE -> DIGIT_AT ones (covered)
  - T3 MISSING_PART -> DIGIT_AT ones -> ASSEMBLE (covered)
  - T4 PLACE_VALUE ones -> ASSEMBLE -> DIGIT_AT tens (covered)
  - T5 ASSEMBLE -> DIGIT_AT tens -> MISSING_PART (covered)
  - T6 ASSEMBLE -> ROUND_TEN -> DIGIT_AT tens (uncovered)
  - T7 COMPOSE -> ADD_TEN more -> PLACE_VALUE ones (uncovered)
  - T8 DIGIT_AT tens -> ADD -> DIGIT_AT ones (uncovered)
  - T9 MISSING_PART -> PLACE_VALUE tens -> ASSEMBLE (covered)
  - T10 DIGIT_AT ones -> MISSING_PART -> PLACE_VALUE ones (covered)
  "Covered" = every operation in the chain is pool-trainable
  (DIGIT_AT, PLACE_VALUE, ASSEMBLE, MISSING_PART). Expected
  answers are computed by executing the labelled chain through
  the executor at generation time; any chain that fails to
  execute is a generation defect and aborts generation.
  Operand ranges mirror Stage 1's gencomp discipline, with the
  constraints each chain's semantics require (e.g. T5/T10 draw
  the MISSING_PART known part no larger than the register it is
  taken from). The set's sha256 is recorded in the results
  document and the recovery record **before any evaluation uses
  it**; the set is evaluation-only forever, and its labels never
  enter training (the Planner trains nothing in any case).

## 6. Metrics, bars, failure classification

Per set, per system (section 2.5), reported separately:

- per-step OPERATION SELECTION and ARGUMENT BINDING (sentinel-
  aware, section 4), joint per step and end-to-end;
- end-to-end FINAL CORRECTNESS;
- plan-length accuracy (planner modes): predicted steps vs
  labelled chain length;
- premise-rule violations (planner modes): must be 0;
- recovery accounting (planner): items whose winning path began
  above tau vs recovered after a failed first attempt.

**Bars (Gate G2, from the programme spec, restated):**

- Two-step: planner FINAL CORRECTNESS >= the Stage 1 two-cycle
  learned result — and, per this engine's brief, strictly
  **beats** it (baseline 0/60) — with premise violations = 0.
- Three-step: planner FINAL CORRECTNESS **>= 2x the neural-only
  reference** on the same items and **> router** chains, with
  premise violations = 0.
- Every failed plan is classified; unclassified failures block
  the gate. Classification: for a completed-but-wrong plan, the
  first step whose chosen (operation, arguments) differs from
  the labelled chain decides — operation differs: **selection**;
  operation equal, arguments differ: **binding**. For an
  incomplete plan, the failing step's observed signals decide:
  decomposition produced the wrong step count or an unresolvable
  reference: **plan-shape**; the argmax class failed to bind and
  no candidate bound completely: **binding**; bound candidates
  failed execution and none executed: **execution**; no
  candidate rose above tau and none was executable:
  **selection**.

## 7. Boundaries and non-goals

Everything EXPERIMENTAL; lineage s2400; main untouched; nothing
live; suites and heavy runs through `modula-agent-run`, one at a
time. No free-form code generation as plan steps. No planning
over operations outside Stage 1's library. No learned planner
weights in v1. No new training material; the selector is Stage
1's, frozen. Frozen evaluation sets untouched; the three-step
set is new *evaluation* material under the mission's sealed-set
rules, never training material. Scores are never changed after
results arrive.
