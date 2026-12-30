# Operations Engine — results (Engine 1 of the Engines Programme)

Built 2026-12-30 on branch engines/operations, base 55285ea
(Stage 1 tools commit). Design and registered bars:
docs/v1/OPERATIONS-ENGINE.md (committed before the build, per
programme rule 3). All runs on the VPS under modula-agent-run.
Logs: /root/cordon-diagnosis/runs/engines/ops-logs/.

## What was built

A standalone operation registry in tools/opsreg/, all Cordon:

- opsreg_lib.cor — the twelve Stage 1 operations as versioned
  registry entries (all @v1, registry opsreg-1), implemented over
  exact digit arrays; per-operation descriptors (signature,
  binder slot schema DECODED / EXTRACTED / DERIVED, operand
  domain, rendering rule, pool-trainable flag); an independent
  native-i64 reference implementation per operation; the
  registered mutant sets; the generated-case harnesses; and the
  registry bundle form (op NAME@vVERSION;registry=opsreg-1;
  checker=opsreg-qual-1) for Bleed bundles at integration.
- opsreg.cor — driver: list / qualify / exec / mutants.
- opsreg_diff.cor — evidence driver linking the Stage 1 library:
  the section 5.3 differential and the section 5.4 label
  reproduction.

## Qualification evidence (design section 5)

### 5.1 Execution accuracy — 100.0% on every operation

136,492 generated cases in total, each checked against the
independently written native-i64 reference (value, text, ok-flag):

| operation | cases | ok |
|---|---|---|
| DIGIT_AT | 13,336 | 13,336 |
| PLACE_VALUE | 13,336 | 13,336 |
| WORTH | 16,290 | 16,290 |
| ASSEMBLE | 10,000 | 10,000 |
| COMPOSE | 10,000 | 10,000 |
| MISSING_PART | 20,000 | 20,000 |
| EXPAND | 10,000 | 10,000 |
| WORDS_TO_NUMBER | 100 | 100 |
| NUMBER_TO_WORDS | 100 | 100 |
| ADD_TEN | 13,330 | 13,330 |
| ROUND_TEN | 10,000 | 10,000 |
| ADD | 20,000 | 20,000 |
| words round-trip | 100 | 100 |

The word operations' 100-case rows are their whole finite domain,
exhaustive, plus the full parse(render(n)) round-trip — the
disclosed deviation from the 10,000-case floor, as registered in
the design.

### 5.2 Mutation qualification — 48/48 mutants killed

Four registered mutants per operation (design section 5.2), each
run against the operation's full case list until its first
disagreement with the reference (the kill; @n = cases run to the
kill):

| operation | M1 | M2 | M3 | M4 |
|---|---|---|---|---|
| DIGIT_AT | @5 | @17 | @18 | @6 |
| PLACE_VALUE | @18 | @5 | @5 | @6 |
| WORTH | @118 | @22 | @18 | @1 |
| ASSEMBLE | @2 | @101 | @1 | @101 |
| COMPOSE | @101 | @2 | @2 | @1 |
| MISSING_PART | @4 | @4 | @1 | @5 |
| EXPAND | @2 | @11 | @1 | @2 |
| WORDS_TO_NUMBER | @22 | @22 | @1 | @21 |
| NUMBER_TO_WORDS | @1 | @22 | @22 | @2 |
| ADD_TEN | @1 | @1 | @10001 | @1 |
| ROUND_TEN | @6 | @2 | @5 | @6 |
| ADD | @110 | @1 | @2 | @1 |

All 48 kills as logged: MUTANT TOTAL killed=48/48, REGISTRY
QUALIFICATION: PASS.

Two kills worth naming (also in opsreg_fixtures.md): ADD_TEN M3
(direction ignored) dies only at case 10,001, the first dir=-1
case — the case list's negative-direction block is load-bearing.
MISSING_PART M2 (role-swapped subtraction) dies on the
out-of-domain known = N+10 cases, where the correct operation
refuses.

### 5.3 Differential vs the Stage 1 executor — 0 disagreements

Registry exec vs tools/controller/ctrl_lib.cor (55285ea) on all
136,492 generated cases: zero disagreements on value, text, and
ok-flag, for every operation. Zero behaviour change for the
vocabulary as built is proven, not asserted.

### 5.4 Label reproduction — 480/480 through the registry

Labels derived mechanically by the Stage 1 derivation, executed
through the REGISTRY: pool 180/180, fit 60/60, gen 60/60,
phr1 60/60, phr2 60/60, carry 60/60. (Evaluation-only verification
use of the sealed items, as in Stage 1; nothing trained or tuned.)

### Compliance

COMPLIANCE: PASS on the final tree (the gate's own verdict line;
log in ops-logs/compliance.log). Everything added is .cor / .md.

## Covered / uncovered split (restated, per programme rule)

Pool-trainable (the Stage 1 selector was trained to emit these):
DIGIT_AT, PLACE_VALUE, ASSEMBLE, MISSING_PART — 4 of 12.
Registered, executable, oracle/router-coverable, NOT
selector-trainable under the pool-only rule: WORTH, COMPOSE,
EXPAND, WORDS_TO_NUMBER, NUMBER_TO_WORDS, ADD_TEN, ROUND_TEN,
ADD — 8 of 12. This build changes nothing about that split;
widening training material remains Andrei's Stage 2 decision.

## Gate G1 — status: OWED AT INTEGRATION (not claimed)

G1 requires the Stage 1 sealed matrix re-run against a
registry-loaded executor, reproducing Stage 1's results exactly.
At build time Stage 1's results document (its milestone M6) had
not landed, and its executor is not registry-loaded; the registry
here is standalone. What this build carries into integration:
execution accuracy at the Stage 1 standard as a system (5.1),
mutation qualification Stage 1 never had (5.2), proven
zero-behaviour-change equivalence with the Stage 1 executor
(5.3), and full label reproduction over the frozen material
(5.4). At integration, the remaining acts are: load the registry
in the executor path, emit the registry bundle form, and re-run
the sealed matrix.

Divergence note: the registry was built to Stage 1's DESIGN
(docs/v1/SYMBOLIC-CONTROLLER.md) and to its committed library at
55285ea. Stage 1's own clone showed uncommitted work in progress
on tools/controller/controller.cor (the driver) at build time;
ctrl_lib.cor — the library this registry is proven equivalent
to — stood at the committed 55285ea. If Stage 1's landed
implementation changes the library's semantics, sections 5.3/5.4
must be re-run against the landed version at integration and
any divergence reported by name.
