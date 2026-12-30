# 2 · Intent

**The patch fixes the webgate wall-clock fallback in
`tools/webgate.cor`.** When the gateway's system-clock read fails,
`wg_wall_ms()` falls back to the runtime's monotonic clock, and
`wg_iso()` renders that monotonic value as if it were epoch time.
The result, found live by the 2026-12-30 estate completeness audit
and corrected (by annotation) in the log at 09:55–09:56 that day:
fetch-log lines stamped `1970-01-01T07:50:09Z`. Reproduced in a
sandbox from the unpatched code by this pipeline's own suites:

```
{"ts":61856496,"iso":"1970-01-01T17:10:56Z","event":"c3-probe","detail":"held-out integration probe"}
```

The fetch log is a *provenance* record — source URL, fetch time,
sha256. A provenance record carrying a false timestamp is worse
than one carrying an honest marker, because downstream evidence
cites those fields.

**What the patch does** (three functions, one file):

- `wg_wall_ms()` returns the sentinel **-1** when the clock read
  fails (missing file, or implausible value), instead of the
  monotonic clock. Its comment is rewritten to record the doctrine.
- `wg_iso(ms)` renders a negative input as exactly **`UNAVAILABLE`**.
- `wg_today()` returns **`UNAVAILABLE`** as the daily-budget day
  key when the clock has failed, so the budget keeps counting
  under one stable, honest key.

**The specification it answers** is
`tools/code/specs/webgate-wallclock.md` (copied into this pack as
`spec.md`), written from the gateway's design documents and the
Four-States Doctrine *before* the patch was authored. The suites
were run against the unpatched file first: they fail there, for
the spec's reasons (§4) — the tests are not fitted to the patch.

**Generation provenance.** The patch was authored by the Cordon
Code build agent (an assistant) using this pipeline's tooling —
*tool-assisted generation*, honestly labelled. The served neural
model was **not** consulted: its API answers
`{"error":"authorization required"}` and this pipeline holds no
credentials for it. The charter's measured baseline for unaided
neural generation (15/15 trained shapes, 8/16 unseen, with
constant-slips) stands in `docs/v1/CORDON-CODE.md` §4. At this rung
of the ladder, the verify side is the product.
