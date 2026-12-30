# Feedback-loop fixtures — recorded evidence for Engine 4

Design: `docs/v1/FEEDBACK-LOOP.md`. Implementation: the
`evalfb` subcommand and the `fb_*` section of
`tools/controller/controller.cor` (pure additions; Stage 1's
functions are unmodified). No fixtures are loaded from files at
runtime by `evalfb` — its inputs are Stage 1's own artefacts —
so this file records the *verification contracts* and where
their evidence lives, following the estate's fixtures pattern.

## Baseline reproduction (the no-loop control)

`evalfb`'s per-item output rows carry Stage 1's twelve columns
for the first attempt, computed by Stage 1's own `ctrl_predict`
path. Contract: those columns are byte-identical to Stage 1's
recorded rows for every set and head set. Evidence: the
unmodified Stage 1 controller rebuilt from this tree reproduced
all 14 of Stage 1's recorded row files exactly (a2a and s2400 ×
fit, gen, phr1, phr2, carry, code-fit, code-var), and the
`evalfb` first-attempt columns were diffed against the same
files after the loop was added — identical. Row files:
`/root/cordon-diagnosis/runs/engines/feedback/results/`.

## Binder mirror check

The loop's retry construction binds through `fb_bind`, a mirror
of `ctrl_predict`'s binder with optional forced decodings.
Contract: with no forcing, `fb_bind` reproduces the first
attempt's binding exactly on every bound item. `evalfb` asserts
this per item and reports the count as `mirror_mismatch` in its
summary line; every run of the sealed matrix reported
`mirror_mismatch=0`.

## Traces

Every item that enters the loop writes a trace block (prompt,
first selection with its probability, failure class, excluded
selection, retry candidate with its score, retry execution and
Bleed mark, expected answer, outcome) to the trace file named on
the `evalfb` command line. Trace files:
`/root/cordon-diagnosis/runs/engines/feedback/traces/`. The two
traces quoted in `docs/v1/FEEDBACK-LOOP-RESULTS.md` are copied
verbatim from `a2a-phr2-trace.txt`.

## Registered gate

Recovery rate > 0 with harm = 0, and FINAL CORRECTNESS with the
loop ≥ without it on every set, with at least one set strictly
improved — else the recommendation is removal. Additionally
registered in the design doc: recovered-wrong > recovered-correct
across the matrix also yields a REMOVE recommendation. The
verdict is in `docs/v1/FEEDBACK-LOOP-RESULTS.md`.
