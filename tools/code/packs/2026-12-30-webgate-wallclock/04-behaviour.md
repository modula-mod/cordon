# 4 · Independent behaviour evidence (Tier C1) + mutation qualification

The C1 suite (`tools/code/tests/wgclock_c1.cor`) derives from the
spec — never from the implementation — and is merged with the
candidate's *own* wall-clock functions, sliced mechanically by
`tools/code/extract.cor` (byte-identical; the extracted units are
in `artefacts/`). Expectations come from the spec and from the
system `date` oracle, an independent civil-date implementation.
The driver runs three environments: **healthy** (clock read
succeeds), **missing** (the read's file cannot be created),
**garbage** (the read cannot yield a plausible value).

## Candidate results — 17 checks, 0 failures

| Scenario | Checks | Result | Evidence line (verbatim) |
|---|---|---|---|
| healthy | 5/5 | PASS | `ts=1798625307970`, `wg_iso(ts)=2026-12-30T10:08:27Z oracle=2026-12-30T10:08:27Z` |
| missing | 6/6 | PASS | `ts=-1 iso=UNAVAILABLE today=UNAVAILABLE` |
| garbage | 6/6 | PASS | `ts=-1 iso=UNAVAILABLE today=UNAVAILABLE` |

## The same suites against the unpatched base — they fail

| Scenario | Result | Evidence line (verbatim) |
|---|---|---|
| healthy | 5/5 pass | (the healthy path was never broken) |
| missing | 0/6 | `ts=61800285 iso=1970-01-01T17:10:00Z today=1970-01-01` |
| garbage | 0/6 | `ts=61800296 iso=1970-01-01T17:10:00Z today=1970-01-01` |

61,800,285 is a monotonic millisecond count (≈17.2 h since boot)
rendered as January 1970 — the audit's live finding, reproduced.
A suite that passes on the defective code would approve nothing;
this one does not.

## Mutation qualification (charter §3)

Six mutants of the candidate's own functions, each generated
mechanically with exactly one mutation (per-mutant diffs in
`artefacts/mutant-diffs/`). A suite earns the right to approve
only by killing them. **6/6 killed.**

| Mutant | Mutation | Killed by |
|---|---|---|
| M1 `wg_wall_ms` | missing-file branch falls back to `now_ms()` — *the original bug* | C1 + C2 (missing) |
| M2 `wg_wall_ms` | sentinel drifts `-1` → `0` | C1 + C2 (missing, garbage) |
| M3 `wg_iso` | the `UNAVAILABLE` guard removed | C1 + C2 (missing, garbage) |
| M4 `wg_today` | unconditional substring (baseline form) | C1 + C2 (missing, garbage) |
| M5 `wg_iso` | day divisor `86400000` → `86400001` | **C2 only** — see below |
| M6 `wg_pad2` | zero-padding removed | **C2 only** — the sweep's single-digit fields |

M1's kill, verbatim: `EVIDENCE missing ts=61956588
iso=1970-01-01T17:12:36Z` → FAIL on the sentinel checks. The
original defect, reintroduced as a mutant, is caught by the same
suite that caught it in the base.

**M5 deserves its sentence.** The divisor mutant is
near-equivalent: because the remainder line still uses 86400000,
its output differs from correct only for inputs within a narrow
window after each day boundary (~0.02% of inputs). C1's
current-time checks did **not** kill it. C2's sweep did — first at
the boundary value `951782400000` (2000-02-29), where it renders
the previous day. Reported plainly: against M5-class mutants, C1
alone is unqualified; the tiered design is what earns this kill.
