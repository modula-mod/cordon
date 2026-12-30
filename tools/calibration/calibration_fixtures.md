# Calibration fixtures — recorded evidence for Engine 5

Design: `docs/v1/ABSTENTION-CALIBRATION.md`. Results:
`docs/v1/ABSTENTION-CALIBRATION-RESULTS.md`. Tools:
`tools/calibration/calibration.cor` (driver) and
`tools/calibration/calib_lib.cor` (frozen copy of Stage 1's head
machinery at `55285ea`, verbatim by line range).

## Artefacts (run directory, not in-tree)

`/root/cordon-diagnosis/runs/engines/calib/`:

- `a2a-calib.txt`, `s2400-calib.txt` — the frozen calibrators
  (CALIB1 format: theta, feature mean/std, weights, bias).
  A2a: theta 0.95. s2400: theta 0.85.
- `fit-a2a.log`, `fit-s2400.log` — pool 5-fold OOF fitting logs
  (fold records, theta grid, pool reliability curves).
- `eval-<ckpt>-<set>.log` — per-set PAIR / FAMILYPAIR lines and
  reliability bins; `*-decisions.tsv` — per-item decision logs
  (idx, family, labelled op, covered, p1, calibrated prob,
  baseline abstain, calibrated abstain, final, Bleed mark).

Inputs (Stage 1's frozen artefacts, unmodified):
`/root/cordon-diagnosis/runs/ctrl/{heads,dumps,labels}/`, items in
`/root/mind-runs/repr/*-r0.tsv` and
`/root/cordon-diagnosis/runs/atomic/sets/code-*.txt`.

## Verification contracts

- **Baseline reproduction (design section 2).** This engine's
  tau-baseline aggregates reproduce Stage 1's recorded per-item
  learned rows (`runs/ctrl/results/a2a-learned-*.tsv`) EXACTLY on
  all seven sets — final correctness, abstention counts and
  PROVEN counts: fit 59/1/59, gen 50/9/50, phr1 0/42/18,
  phr2 3/37/16, carry 32/0/60, code-fit 0/9/6, code-var 0/14/2.
  On the pool itself the baseline reproduces Stage 1's own
  `controller eval` on the train set (final 176/180,
  over-abstention 4, family finals 49/48/35/44).
- **Fold sanity.** Fold-0 heads trained under the as-built
  settings (design section 8): OP accuracy 0.972 on fold-test,
  NUM decode 36/36, predict final 35/36. Under the committed
  tip's settings the same fold's NUM heads score 0.13 on their
  own training rows — the recorded divergence.
- **Compliance.** `COMPLIANCE: PASS` and `FOREIGN-GATE: PASS`
  on this engine's final tree (commands as in
  `tests/run_tests.sh`, run standalone).
