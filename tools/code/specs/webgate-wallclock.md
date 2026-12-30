# Spec — webgate wall-clock honesty

**Status:** independent specification for the Cordon Code milestone-1
patch. Written from the gateway's own governing documents —
`docs/v1/INTERNET-ACCESS-DESIGN.md`, `docs/v1/INTERNET-ACCESS.md`
(the as-built record) and the Four-States Doctrine (Andrei,
2026-12-29) — *before* the patch was authored. The test suites under
`tools/code/tests/wgclock_*` derive from this spec, not from the
implementation. The implementation under test is the wall-clock
group of `tools/webgate.cor`: `wg_wall_ms`, `wg_iso`, `wg_now_iso`,
`wg_today`, and their consumers (fetch log, event log, response
envelope, daily-budget day key, request ids).

## Why this spec exists

The gateway's fetch log is a provenance record: source URL, fetch
time, sha256 of received bytes. The 2026-12-30 estate completeness
audit found live log lines whose `iso` field reads
`1970-01-01T07:50:09Z` — the runtime's monotonic clock (milliseconds
since boot) rendered as if it were epoch time, produced by
`wg_wall_ms`'s fallback when its system-clock read failed. A
provenance record carrying a false timestamp is worse than one
carrying an honest marker: downstream evidence (including this
programme's own correction entries in that log) cites those fields.

## Requirements

- **S-1 (no fabricated time).** Every timestamp the gateway emits —
  fetch-log `ts`/`iso`, event-log `ts`/`iso`, envelope `fetched_at` —
  is either a true wall-clock epoch time or an explicit
  unavailability marker. A monotonic-clock value is never presented
  as epoch time.
- **S-2 (valid read).** The wall clock is read from the system
  clock. A read is valid only if it yields a plausible epoch-ms
  value: an integer ≥ 1,000,000,000,000 (2001-09-09). A missing,
  unreadable, unparsable or implausible read is a *failure*.
- **S-3 (failure marking).** On wall-clock failure: the numeric
  timestamp is the sentinel **-1**; the ISO field is exactly the
  string **`UNAVAILABLE`**; the daily-budget day key is exactly
  **`UNAVAILABLE`**. (Four-States: UNAVAILABLE is a state, stated —
  never a fabricated value.)
- **S-4 (success shape).** On a valid read: `ts` ≥ 10^12; the ISO
  field is the correct UTC ISO-8601 rendering of `ts` at second
  precision; the day key is the first 10 characters of that
  rendering (`YYYY-MM-DD`).
- **S-5 (renderer correctness).** The epoch→ISO renderer is correct
  for all non-negative epoch-ms inputs, including leap days,
  century boundaries and pre-2001 values. (The renderer is not the
  defect; this requirement pins it so a fix cannot silently break
  it.)
- **S-6 (enforcement continuity).** Under a *persistent* wall-clock
  failure the day key is stable across calls, so the daily budget
  keeps counting under one key instead of resetting per call. When
  the wall clock recovers, the day key becomes the true date.

## Explicitly out of scope

Whether *fetching itself* should be refused while the clock is
unavailable (fail-closed) is **not** decided by this spec. The spec
requires honest marking; refusal is a policy change reserved for
human ruling, and the evidence pack flags it as such.
