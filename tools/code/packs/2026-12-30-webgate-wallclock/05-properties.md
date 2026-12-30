# 5 · Property evidence (Tier C2)

The C2 suite (`tools/code/tests/wgclock_c2.cor`) checks invariants
stated from the spec, over generated inputs — a different question
from C1's exact cases:

- **P-1 (S-1)** In every environment, an emitted `ts` is either
  the -1 sentinel or a plausible epoch-ms (≥ 10^12) — never a
  value in [0, 10^12), the monotonic clock's range.
- **P-2 (S-3)** Sentinel, ISO marker and day key move together:
  all honest-marker, or all real values, never mixed.
- **P-3 (S-5)** The epoch→ISO renderer agrees with the independent
  `date` oracle on **128 values**: a fixed boundary set (epoch 0,
  leap days 2000-02-29 and 2024-02-29, the 2100 non-leap century
  boundary, the 2026-12-30 audit date, the 10^12 plausibility
  floor) plus 120 values from a deterministic LCG (seed 424243).
- **P-4 (S-6)** Under a persistent read failure, the sentinel and
  day key are stable across repeated calls.

## Candidate results — 11 checks, 0 failures

| Scenario | Checks | Result |
|---|---|---|
| healthy | 3/3 | PASS |
| missing | 4/4 | PASS |
| garbage | 4/4 | PASS |

The 128-value renderer sweep passed in every scenario (the
renderer is environment-independent). Against the unpatched base,
C2 fails in the missing and garbage scenarios on P-1/P-2/P-4
(e.g. `ts=61856036 iso=1970-01-01T17:10:56Z`) and passes healthy —
the same shape as C1, reached by independent reasoning. C2 is
also the suite that kills mutants M5 and M6, which C1 cannot
(§4).
