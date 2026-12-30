# 7 · Scope statement

**The patch touches:** `tools/webgate.cor` only — the bodies of
`wg_iso`, `wg_today`, `wg_wall_ms` and the `wg_wall_ms` comment
(+14 / −5 lines; see `01-diff.patch`). Base revision: branch
`cordon-one/first-useful` @ `c94908d`, file sha256
`b27cb8e7…` → candidate `40dfce7d…`.

**Consumers whose behaviour changes** (all inside the same file,
all enumerated by grep before the patch was written): the
fetch-log and event-log `ts`/`iso` fields, the envelope
`fetched_at`, the daily-budget day key (`wg_load_state`, the
fetch-path rollover), and request ids (`wg-<ms>-<n>` becomes
`wg--1-<n>` while the clock is unavailable — still unique via the
request counter). Durations (`f.ms`) continue to use the
monotonic clock, correctly — they are intervals, not timestamps,
and are untouched.

**Deliberately not touched:** the fetch transport, allowlist,
SSRF guard, rate limiter, budget limit (500/day), kill switch,
licence handling, the deployed service, the live state directory
`/srv/cordon-webgate`, and every other file in the tree. The patch
exists only as this pack's diff and as a candidate copy in the
run directory — **it has not been applied to the tree, deployed,
or merged anywhere.**

**Contamination check** (charter §6): the sealed certification
forms (`tools/certification/forms/form-{A,B,C}.jsonl`) were
searched for this programme's identifiers (`wg_wall_ms` — no
hits) and this run's artefacts for certification material (none;
log in `artefacts/contamination.log`). The certification's
code-generation exclusion stands: **no certification claim is
made from this work.**
