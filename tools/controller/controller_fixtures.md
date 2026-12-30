# Controller fixtures — recorded evidence for Stage 1

Design: `docs/v1/SYMBOLIC-CONTROLLER.md`. Tools:
`tools/controller/controller.cor` (driver) and
`tools/controller/ctrl_lib.cor` (items, labels, executor, router,
Bleed claim-check). No fixtures are loaded from files at runtime by
the ops harness — its cases are generated in-code — so this file
records the *verification contracts* and where their evidence
lives, following the estate's fixtures pattern.

## Label derivation (selection benchmark)

Labels are derived mechanically from item structures (family +
metadata + prompt spans) by `ctrl_derive_label`. The verification
is programmatic and total: `controller labels ITEMS OUT` executes
every labelled (operation, arguments) pair through the symbolic
executor and requires the rendered result to equal the item's
sealed expected answer. Any mismatch is printed by name (index,
family, expected, got) and the subcommand exits 1. Label files and
the run logs live with the run artefacts:
`/root/cordon-diagnosis/runs/ctrl/labels/` and
`/root/cordon-diagnosis/runs/ctrl/logs/`.

## Executor harness

`controller ops` checks every operation against an independently
written native-i64 reference: DIGIT_AT / PLACE_VALUE / WORTH over
0..9999 (10,000 cases each), ASSEMBLE exhaustive 100×100, ADD
exhaustive 100×100 plus 10,000 sampled wide pairs, COMPOSE /
MISSING_PART / EXPAND / ADD_TEN / ROUND_TEN over 0..9999 (10,000
each). The two word operations have a finite domain of 100 values
(0..99): exhaustive over the domain plus a full
parse(render(n)) == n round-trip — a deliberate, disclosed
deviation from the 10,000-case floor (design §6). The number-word
tables are additionally verified against the 22 sealed words/spell
items by the oracle row of the evaluation (an independent generator
produced those items).

## Composition set

`controller gencomp` procedurally generates the sealed composition
evaluation set (60 items, templates G1–G10, LCG seed 501001,
deterministic: regeneration reproduces the identical file). The
set is evaluation-only; its labels never enter training. Its
sha256 at seal time is recorded in
`docs/v1/SYMBOLIC-CONTROLLER-S1-RESULTS.md`.

## Recorded derivations worth naming

- WORTH's place is the *most significant* occurrence of the digit:
  the sealed worth family contains 88 (digit 8, answer 80) and 55
  (digit 5, answer 50), which fix the rule.
- EXPAND renders a zero ones part plainly ("10 + 0").
- The sealed ROUND family contains no ones-digit-5 item, so the
  half-up boundary is a convention of the executor, unverifiable
  from the sealed material.
