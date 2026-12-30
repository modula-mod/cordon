# Operations Engine fixtures — recorded evidence

Design: `docs/v1/OPERATIONS-ENGINE.md`. Results:
`docs/v1/OPERATIONS-ENGINE-RESULTS.md`. Tools:
`tools/opsreg/opsreg_lib.cor` (registry, references, mutants,
harnesses), `tools/opsreg/opsreg.cor` (list / qualify / exec /
mutants), `tools/opsreg/opsreg_diff.cor` (differential + label
reproduction; links the Stage 1 library). No fixtures are loaded
from files at runtime by the qualification harness — its cases
are generated in-code per design section 5.1 — so this file
records the verification contracts and where their evidence
lives, following the estate's fixtures pattern.

## Contracts

- `opsreg qualify` exits 0 only if every operation passes
  execution accuracy (100.0% vs the independent native-i64
  references) AND every registered mutant (48) is killed. A
  surviving mutant fails the run and, per the design, indicts
  the harness, not just the operation.
- `opsreg_diff diff` exits 0 only on zero disagreements between
  the registry executor and the Stage 1 executor
  (`tools/controller/ctrl_lib.cor` at 55285ea) over the same
  generated cases.
- `opsreg_diff labels` derives labels mechanically (Stage 1
  derivation) and executes them through the REGISTRY; exit 0
  only at full reproduction of the items' expected answers.

## Evidence locations (run artefacts, 2026-12-30)

- /root/cordon-diagnosis/runs/engines/ops-logs/qualify.log
- /root/cordon-diagnosis/runs/engines/ops-logs/diff.log
- /root/cordon-diagnosis/runs/engines/ops-logs/labels.log
- /root/cordon-diagnosis/runs/engines/ops-logs/compliance.log
- Recovery record: /root/cordon-diagnosis/runs/engines/RECOVERY-OPS.md

## Recorded notes

- ADD_TEN mutant M3 (direction ignored) is killed at case 10,001
  — the first dir=-1 case. Every dir=+1 case agrees with it by
  construction; the case list's dir=-1 block is what kills it.
  Named here so a future case-list edit does not silently
  un-kill it.
- MISSING_PART's case list includes known = N+10 (the
  out-of-domain form): the correct operation refuses (ok=false)
  there, which is what kills mutant M2 (role-swapped, always ok).
- The two word operations' domain is 100 values; exhaustive +
  round-trip is the disclosed deviation from the 10,000-case
  floor (design section 5.1), inherited from Stage 1.
