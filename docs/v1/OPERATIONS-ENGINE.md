# Operations Engine — design (Engine 1 of the Engines Programme)

Written 2026-12-30, before any Operations Engine code. Bars in this
document are registered before measurement and are not adjusted
afterwards (Engines Programme rule 3). Companion spec:
ENGINES-PROGRAMME.md, Engine 1 section. Interface contract:
docs/v1/SYMBOLIC-CONTROLLER.md (Stage 1 design) — the 12-operation
vocabulary, the binder slot schema, and the Bleed reproduction
bundle. Everything here is EXPERIMENTAL; the canonical lineage does
not move; nothing goes live.

## 1. Purpose

Stage 1's executor (tools/controller/ctrl_lib.cor at base commit
55285ea) is a fixed 12-operation library, verified once by its own
harness. The Operations Engine turns that library into a standing
registry: every operation the hybrid may use is versioned, exactly
implemented, and qualified by adversarial (mutation) testing before
the selector may emit it. The registry is the growth path: widening
the vocabulary becomes safe and cumulative, one qualified operation
at a time.

## 2. What the registry provides

- To the executor: qualified operation descriptors — name,
  signature, operand domain, binder slot schema, rendering rule,
  operation version, registry version, verification status. An
  unqualified or stale-version operation is not executable.
- To the selector and binder: the authoritative class list and the
  per-operation slot schema (DECODED / EXTRACTED / DERIVED, per the
  Stage 1 design section 4), so selection, binding and execution
  cannot drift onto different vocabularies.
- To Bleed: the operation name and version carried inside the
  reproduction bundle, so a PROVEN claim names the exact procedure
  that was re-executed. Stage 1 bundles carry checker=ctrl-aki-1;
  the registry bundle form is
  op=NAME@vVERSION;registry=opsreg-REGVERSION;checker=opsreg-qual-1.
  Wiring that form into the hybrid path is integration work, owed
  with Gate G1's matrix reproduction (section 6).

## 3. Registry contents (v1)

Registry version 1. All twelve Stage 1 operations, each at version
1, implemented over exact digit arrays (no floats), with semantics
identical to the Stage 1 design section 3 and the recorded
derivations in tools/controller/controller_fixtures.md (WORTH takes
the most significant occurrence; EXPAND renders "T + O" including a
zero ones part; ROUND_TEN is half-up by convention).

Pool-trainable classes (the covered split, restated as the
programme requires): DIGIT_AT, PLACE_VALUE, ASSEMBLE, MISSING_PART
are the four classes the Stage 1 selector was trained to emit. The
other eight (WORTH, COMPOSE, EXPAND, WORDS_TO_NUMBER,
NUMBER_TO_WORDS, ADD_TEN, ROUND_TEN, ADD) are registered,
executable, and oracle/router-coverable, but NOT selector-trainable
under the pool-only rule. Registering an operation never makes it
learnable; widening training material is Andrei's Stage 2 decision.

## 4. Versioning rules

- An operation's version bumps on ANY behavioural change to its
  implementation or rendering rule. A version bump requires full
  re-qualification (section 5) of that operation and re-verification
  of all others (the regression rule), plus a fresh label
  reproduction run (section 5.4).
- The registry version bumps when the operation set, any
  descriptor's slot schema, or the qualification standard changes.
- Descriptors record, per operation: cases run, execution accuracy,
  mutants seeded, mutants killed, differential disagreements.
  A descriptor whose recorded evidence does not match a fresh
  qualification run is stale and the operation is unqualified until
  re-qualified.

## 5. Qualification standard (registered bars)

An operation is QUALIFIED only when all four checks pass.

### 5.1 Execution accuracy (BAR-EXEC, carried from Stage 1)

100.0% agreement with independently written native-i64 reference
implementations (plain arithmetic, not digit arrays) on generated
cases:

- DIGIT_AT, PLACE_VALUE: (N, place), N in 0..9999 step 3, place in
  {0,1,2,3} — 13,336 cases each.
- WORTH: (N, D), N in 0..9999 step 7 x D in 0..9 (14,290 cases),
  plus N in 0..999 x D in {5,8} for repeated-digit density.
- ASSEMBLE: exhaustive 100 x 100 = 10,000.
- COMPOSE: exhaustive 100 x 100 = 10,000.
- MISSING_PART: N in 0..9999 step 2 x known in {0, N/2, N} —
  15,000 cases.
- EXPAND: N in 0..9999 — 10,000 cases (rendered text compared).
- ADD_TEN: N in 0..9999 with dir=+1 (10,000), plus dir=-1 for
  N in 10..9999 step 3 (3,330).
- ROUND_TEN: N in 0..9999 — 10,000 cases.
- ADD: exhaustive 100 x 100 = 10,000, plus 10,000 deterministic
  sampled wide pairs over 0..9999.
- WORDS_TO_NUMBER, NUMBER_TO_WORDS: the whole finite domain 0..99
  exhaustive (100 cases) plus a full parse(render(n)) == n
  round-trip. This is below the 10,000-case floor by necessity —
  the domain has only 100 values; the deviation is disclosed here
  exactly as Stage 1 disclosed it (design section 6).

### 5.2 Mutation qualification (the Cordon Code standard)

For each operation, the registered mutant set below is seeded into
a defective variant of the operation. The qualification harness
runs the operation's full case list (section 5.1) against each
mutant. A mutant is KILLED when at least one case disagrees with
the reference (wrong value, wrong text, or ok-flag mismatch).
Bar: 100% of mutants killed, for every operation. A surviving
mutant disqualifies the HARNESS, not just the operation: the case
list must be strengthened and this document amended (committed
before re-measurement) — a mutant may never be quietly weakened.

Registered mutants (4 per operation, 48 total):

- DIGIT_AT: M1 place+1; M2 mirrored place (numdigits-1-place);
  M3 returns digit x 10^place; M4 always the ones digit.
- PLACE_VALUE: M1 digit unscaled; M2 scaled by 10^(place+1);
  M3 digit at place+1 scaled by 10^place; M4 returns N.
- WORTH: M1 least significant occurrence; M2 digit unscaled;
  M3 returns the position index; M4 searches for digit D+1.
- ASSEMBLE: M1 a-b; M2 a*10+b; M3 a+b+1; M4 a*100+b.
- COMPOSE: M1 t+o; M2 10*o+t; M3 10*t (drops o); M4 10*t+o+1.
- MISSING_PART: M1 N+known; M2 known-N (role-swapped subtraction);
  M3 N-known+1; M4 returns known.
- EXPAND: M1 renders "O + T"; M2 tens part is the tens digit;
  M3 renders the plain number; M4 ones part equals tens part.
- WORDS_TO_NUMBER: M1 tens token only; M2 unit token only;
  M3 unit value +1; M4 tens word read as its count (twenty -> 2).
- NUMBER_TO_WORDS: M1 renders words of N+1; M2 tens word only;
  M3 unit word "-" tens word (swapped); M4 ones digit replaced by
  the tens digit before rendering.
- ADD_TEN: M1 adds 1*dir; M2 adds 100*dir; M3 ignores dir (always
  +10); M4 flips dir.
- ROUND_TEN: M1 always down; M2 always up (ones>0); M3 threshold 4
  (ones>=4 rounds up); M4 half-down (ones=5 rounds down).
- ADD: M1 no carry propagation (digitwise mod 10); M2 carry-in 1 at
  every column; M3 A-B; M4 A+B+1.

### 5.3 Differential against the Stage 1 executor

The registry implementation must agree with the Stage 1 executor
(ctrl_lib.cor at base commit 55285ea) on every generated case in
section 5.1: zero disagreements, on value, text, and ok-flag. This
is the zero-behaviour-change evidence for the vocabulary as built.

### 5.4 Label reproduction over the frozen material

Labels derived mechanically by the Stage 1 derivation
(ctrl_derive_label) over the training pool (180 items) and the
sealed fit / gen / phr1 / phr2 / carry sets (60 items each),
executed through the REGISTRY, must reproduce every item's expected
answer: 480/480. Code sets are declared OOV and excluded, as in
Stage 1. (Evaluation-only use of sealed items, for verification —
the same use Stage 1's labels subcommand makes. Nothing is trained
or tuned on them.)

## 6. Gate G1 — status

Gate G1 (to Engine 2) requires the Stage 1 sealed matrix re-run
against the registry-loaded executor to reproduce Stage 1's results
exactly. At the time of this build, Stage 1 has committed its
design and tools (55285ea) but its results document (milestone M6)
has NOT landed, and its executor is not yet registry-loaded — the
registry is a standalone artefact on this branch. G1's matrix
reproduction is therefore OWED AT INTEGRATION and is not claimed
here. What this build establishes toward G1: sections 5.1–5.4 —
execution accuracy at the Stage 1 standard, mutation qualification
Stage 1 never had, differential equivalence with the Stage 1
executor on all generated cases, and label reproduction over the
full frozen material. If Stage 1's implementation diverges from
its design doc in its own clone, integration must re-run 5.3/5.4
against the landed version and report any divergence by name.

## 7. Non-goals

No widening of selector training coverage. No operation authored
to fill an evaluation gap. No general plugin system; no
third-party operations. No change to tools/controller/ (Stage 1's
tree) — the registry lives in tools/opsreg/ and reaches the
executor at integration, not by editing Stage 1's files from this
branch.
