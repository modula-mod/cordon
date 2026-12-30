# Evidence pack — webgate wall-clock honesty patch

**Cordon Code milestone 1** · 2026-12-30 · **EXPERIMENTAL**
**Status: PROPOSAL — awaiting human approval. Not applied, not
deployed, not merged. Human approval is the final release
authority (charter §5).**

- **Target:** `tools/webgate.cor`, branch `cordon-one/first-useful`
  @ `c94908d` · base sha256 `b27cb8e7…` → candidate `40dfce7d…`
- **Change:** the wall-clock fallback that rendered monotonic time
  as 1970 epoch timestamps (the 2026-12-30 completeness audit's
  finding) is replaced by the Four-States marker: sentinel `-1`,
  ISO `UNAVAILABLE`, day key `UNAVAILABLE`.
- **Verdicts, per tier, never merged:** V pass · C1 17/17 ·
  C2 11/11 (incl. a 128-value renderer sweep) · C3 6/6 · C3a
  initialisation pass · mutation qualification **6/6 killed** ·
  the same suites **fail on the unpatched base** in every
  behaviour tier.

## Contents (charter §5)

1. `01-diff.patch` — the complete diff against the named base.
2. `02-intent.md` — intent, the issue answered, generation provenance.
3. `03-validity.md` — Tier V: toolchain identity, compile evidence.
4. `04-behaviour.md` — Tier C1 results, baseline contrast, mutation qualification.
5. `05-properties.md` — Tier C2 property evidence.
6. `06-transfer.md` — Tier C3 held-out integration + whole-programme initialisation.
7. `07-scope.md` — what the patch touches and does not touch; contamination check.
8. `08-not-proven.md` — **what this pack does NOT prove** (read before approving).
9. `09-rollback.md` + `09-rollback.patch` — the exact reversal.

Supporting artefacts: `spec.md` (the independent specification),
`artefacts/` (full verify logs for base and candidate, extracted
test units, per-mutant diffs, suite summaries, provenance record,
reader evidence).
