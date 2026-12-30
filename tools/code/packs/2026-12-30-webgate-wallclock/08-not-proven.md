# 8 · What this pack does NOT prove

Stated by the proposer, as the charter requires. A pack that
claimed completeness would fail review on that ground alone.

1. **The live service is unchanged.** Every run happened in
   sandboxes against copies. The deployed gateway still contains
   the fallback this patch removes; the 1970-stamped lines already
   in its log remain there (two correction entries were appended
   by the audit-repair track — annotation, not repair). Landing
   this patch, rebuilding the gateway and restarting its service
   are separate acts, each requiring human approval.
2. **Fetching under a failed clock is a policy question this
   patch does not decide.** The spec required honest marking, so
   the gateway would keep fetching with `UNAVAILABLE` timestamps.
   Fail-closed refusal is arguably more consistent with the
   provenance doctrine. That ruling is Andrei's; the patch does
   not smuggle it in.
3. **The healthy path's clock source is unchanged.** The gateway
   still reads the wall clock by shelling out to `date` once per
   call. This pack proves the failure mode is now honest; it says
   nothing about the read's reliability, latency, or what happens
   if `date` itself returns a plausible-but-wrong time (e.g. a
   mis-set system clock). A wrong-but-plausible clock passes every
   check in this pack.
4. **C3a could not exercise a serving gateway.** Port 18775 is
   held by the live service, so the patched binary was verified
   up to initialisation and the listen attempt — not through a
   live fetch. A full fetch under a sabotaged clock is unproven
   until the patch is deployed to a test instance on a free port
   (the port is a one-line constant, `wg_port()`, but changing it
   for a test was outside this milestone's scope).
5. **The suites judge three functions and their state consumers
   — nothing else in the gateway.** The transport, SSRF guard,
   rate discipline and envelope marking are outside this pack's
   evidence entirely.
6. **Mutation qualification is bounded.** 6/6 mutants killed
   qualifies these suites against these mutation classes
   (fallback restoration, sentinel drift, guard removal, day-key
   truncation, renderer arithmetic, padding). It does not prove
   the suites catch every defect class — M5 showed a
   near-equivalent mutant that only the sweep's boundary values
   caught, and a subtler one could survive both suites.
7. **Generation was tool-assisted, not neural.** This pack is
   evidence about a *pipeline* and a *patch*. It is not evidence
   that the Cordon model can yet find or fix such a defect itself
   (charter §4 baseline stands).
