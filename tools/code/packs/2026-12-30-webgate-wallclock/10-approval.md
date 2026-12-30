# Approval and landing record - webgate wall-clock patch

Ruling (Andrei, 2026-12-30 10:17 GMT, given in chat as a tapped option and confirmed in his own words):
"Approve the patch as proposed — fetches continue, timestamps read UNAVAILABLE"

What was approved, exactly as proposed in this pack:
- wg_wall_ms() returns the sentinel -1 when the system-clock read fails, instead of falling back to the monotonic clock.
- wg_iso(-1) renders exactly UNAVAILABLE.
- wg_today() returns UNAVAILABLE as the budget day key.
- Fetches CONTINUE under a failed clock. The fail-closed variant (refuse fetches while the clock is broken) was presented in the pack as an open ruling and was NOT chosen.

Landing (this commit):
- Source: this pack, 01-diff.patch (sha256 b9be4473d72184314cfee80439c9d345b51d8095c037f790b856897cd1454e54), identical to the provenance diff.
- Applied to tools/webgate.cor on branch cordon-one/first-useful.
- Landed file sha256: 40dfce7dc82a98d92efa592a83e2c57a317e64edaa17fb9091495983c5116a24 - identical to the candidate hash recorded in artefacts/provenance.txt.
- Re-verification on the landed tree (tools/code/verify.sh against the landed tools/webgate.cor; run artefacts at /root/cordon-code-runs/landing-verify-20261230): V pass (74 declarations, 68 fn, all checks passed), C1 pass, C2 pass, C3 pass, C3a pass, mutation qualification 6/6 killed, contamination check clean (no certification form ids in the run artefacts).

Not done by this landing:
- The live cordon-webgate service was NOT rebuilt, restarted or redeployed, and /srv/cordon-webgate was not touched. The running gateway still executes the unpatched code. Redeploy is a separate future act, not authorised by this ruling.
