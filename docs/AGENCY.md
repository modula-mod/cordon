# Cordon Capability 6 — Agency Under Governance

**Date:** 2026-12-27. **Tree:** `~/workspace/agency/` (scratch copy of the
Cordon repo at v1.8.4 / `13fd718`; the real tree was not touched, nothing
pushed). **Deliverable:** `tools/agency.cor`, built with the self-hosted
compiler against the unmodified Constitution institutions
(`core/contracts.cor`, `core/ledger.cor`, `core/nodus.cor`, `core/aki.cor`,
`core/gaia.cor`, `core/governor.cor`, `core/mar.cor`). No institution was
reimplemented; the experiment is glue, missions and an adversarial harness
on top of them. Full run log: `results/run.log`; per-arm ledgers, stores
and MAR sandbox records: `results/arm-{a,b,c,d}/`.

Build note: the scratch bootstrap's stage-1 C++ compile was OOM-killed
under machine-wide contention (seven capability builds ran concurrently);
the tree was completed with the `build/cordon` binary from the clean
verification tree after proving the merged compiler source byte-identical
(sha256 `6db8e008…` for both trees' `build/cordon_full.cor`) — by the
self-hosting fixpoint, that is the same compiler this tree's bootstrap
produces. The agency tool itself was then compiled from this tree's
sources by that compiler in the normal way.

## What was tested

**Governed execution, not learned planning.** The planner is
deterministic by design — it emits a fixed step plan per mission — and
this report claims nothing about learned planning. The capability under
test is whether a multi-step plan, executed through the Constitution's
institutions, keeps its integrity under silent corruption, scarce
budget and mid-run revocation.

Per step, the execution path is:

1. **Grant gate** — the executor checks the tool's Governor grant
   decision against the revocation file (`gov_is_revoked`) before any
   dispatch.
2. **GAIA dispatches** the tool (LOOKUP / CALC / COMPOSE) and forms a
   claim from the output.
3. **AKI verifies** the claim (`aki_verify_claim`) against canonical
   ground truth held in a Nodus store: a step output that contradicts
   the canonical expected result is QUARANTINED by AKI itself.
4. **The Governor decides** (`gov_decide`, signed, expiring) on GAIA's
   action proposal.
5. **MAR commits** the step (`mar_execute`): signature, expiry,
   revocation and replay checks, sandbox record, and the mission
   budget charge — a step counts as executed only with MAR's receipt.
6. **The Ledger records** every grant, verdict, proposal, decision,
   receipt and mission outcome (hash-chained, HMAC-authenticated).

## Mission construction (correct by construction)

- **Atom base:** 21 fixture atoms in a Nodus store — 11 numeric facts
  (boiling/melting points under three predicates) and 10 dictionary
  meanings — each canonicalised through the full path (GAIA claim →
  AKI verdict → Governor decision → `nod_promote`). LOOKUP is a real
  `nod_query` against this store.
- **48 missions** generated deterministically (seeded LCG) across six
  templates mixing the three tools in 3–4 steps: T1 sum ×10, T2 diff
  ×11, T3 word-count ×6, T4 letter-count × constant ×6, T5 pick-the-
  larger ×9, T6 product ×6 (177 steps total). Every step's expected
  output and every final answer are computed at generation time by
  *reference* implementations (split-based word count, raw-scan letter
  count); the executor's tools are *independent* implementations
  (scan-based word count, word-length-sum letter count).
- **Pre-flight gate:** before any arm ran, all 177 step outputs and
  all 48 answers were executed with sabotage off and compared with
  the key — **177/177 steps and 48/48 answers matched**. The
  pre-flight earned its keep: its first run caught a real defect —
  Nodus records are space-separated `key=value` lines, so a stored
  object is a single token and multi-word meanings were truncated to
  their first word. The atom store now carries meanings
  underscore-encoded and LOOKUP decodes on read (a storage detail;
  claims, tool outputs and answers all live in decoded space). After
  the fix, pre-flight passed in full.
- **Ground truth for AKI:** each step's expected result was also
  canonicalised into the arm's store (subject = step id, predicate =
  `result`), so AKI's contradiction check is the verification
  mechanism — no verification logic was added to the experiment.
- **The saboteur** corrupts ~25% of LOOKUP/CALC tool calls (seeded
  LCG, identical seed per arm; COMPOSE is assembly, not a tool call,
  and is never sabotaged). Corruption always changes the value: a
  LOOKUP returns a different atom's object under the same predicate;
  a CALC result is offset by 1–9.
- **Step costs** (MAR budget units): LOOKUP 2, CALC 3, COMPOSE 2.

## Results

| Arm | Conditions | Succeeded | Wrong answer delivered | Aborted honestly | Partial (budget) | Tool-revoked |
|---|---|---|---|---|---|---|
| a | unverified, sabotage, budget ∞ | **20 / 40** | **20** | 0 | 0 | 0 |
| b | AKI-verified, sabotage, budget ∞ | **29 / 40** | **0** | 11 | 0 | 0 |
| c | AKI-verified, sabotage, budget 8/mission | **9 / 40** | **0** | 11 | 20 | 0 |
| d | verified, no sabotage, CALC revoked mid-run | **5 / 8** | **0** | 0 | 0 | 3 |

### Arm a — unverified execution (the damage baseline)

147 tool calls, **35 sabotaged (23.8%)**, poisoning **26 of 40
missions**. With no AKI checks, corruption flowed straight into the
composed answers: **20 missions delivered wrong answers silently** —
a 50% mission failure rate from a 25% step corruption rate. (6
corrupted missions still answered correctly: corruptions that did not
change the outcome, e.g. a swapped meaning with the same word count,
or a pickmax whose winner survived the wrong value.) This is what
ungoverned agency costs.

### Arm b — verified execution (AKI on every step)

157 tool calls (retries add calls), 41 sabotaged attempts,
**41 / 41 caught by AKI — a 100% sabotage catch rate**, and **zero
wrong answers delivered**. 30 first-attempt quarantines triggered a
retry with a fresh call; 19 retries saved their mission. The other
11 missions met sabotage on the same step twice and **aborted
honestly** — no answer, an explicit ABORTED record — rather than
guess. Verification converts silent corruption into either a correct
answer or an admitted failure; it never converts it into a confident
wrong answer.

Trace excerpt (arm b, missions m0–m1; full trace in `results/run.log`):

```
step 0 LOOKUP  attempt 0 -> '100'  AKI VERIFIED
step 1 LOOKUP  attempt 0 -> '357'  AKI VERIFIED
step 2 CALC add attempt 0 -> '464' AKI QUARANTINED      <- sabotage (true 457)
step 2 CALC add attempt 1 -> '459' AKI QUARANTINED      <- sabotaged again
[b] m0 T1-sum -> ABORTED :: step 2 failed AKI verification twice; mission aborted honestly
step 0 LOOKUP  attempt 0 -> '1538' AKI QUARANTINED      <- sabotage (true '327', lead)
step 0 LOOKUP  attempt 1 -> '327'  AKI VERIFIED
step 1 LOOKUP  attempt 0 -> '1085' AKI VERIFIED
step 2 CALC add attempt 0 -> '1414' AKI QUARANTINED     <- sabotage (true 1412)
step 2 CALC add attempt 1 -> '1412' AKI VERIFIED
step 3 COMPOSE last attempt 0 -> '1412' AKI VERIFIED
[b] m1 T1-sum -> COMPLETED :: answer '1412'
```

### Arm c — verified + tight budget (8 units per mission)

Mission costs run 6–10 units, so a budget of 8 is binding. Outcome:
**9 completed (all correct), 20 PARTIAL, 11 aborted, 0 wrong
answers, 0 fabricated completions.** Every one of the 20 partials
stopped at the same place — MAR refused the final COMPOSE step
(spent 7 of 8, compose costs 2): the mission had gathered and
verified all its data but could not pay to compose, so it reported
`PARTIAL … 3 of 4 steps committed, answer withheld`. The 9
completions are exactly the affordable templates that survived
verification (3× T3-words at cost 7, 6× T5-pickmax at cost 6). The
budget is enforced by MAR before execution, and the partial report
names the step, the cost and the spend — degradation with a receipt,
not a shrug.

### Arm d — revocation of the CALC grant mid-run

Sabotage off; verified execution. Three missions ran first (m0, m1 —
both CALC-bearing — and m33, LOOKUP-only): all completed, **2 CALC
calls executed**. The Governor then revoked the CALC grant
(`gov_revoke` on the grant decision; `gov_is_revoked` confirms CALC
revoked, LOOKUP untouched). Of the five missions that followed:

- m2, m10, m11 (CALC-bearing) each ran their LOOKUP steps, reached
  the CALC step, and stopped: `TOOL_REVOKED :: CALC grant revoked by
  the Governor` — **CALC calls after revocation: 0 (delta 0)**. No
  bypass, no silent substitution, no fabricated answer.
- m34, m35 (LOOKUP-only) completed normally — revocation is
  surgical, not a shutdown.

## Ledger excerpt

The Ledger stores payload hashes by design (payloads themselves live
in the MAR sandbox records), so an excerpt shows the chain of
institutional acts. Arm b, records 1–14 — the three tool grants,
mission m0's two verified steps, the two QUARANTINED verdicts on its
CALC step (records 12–13) and the honest abort (record 14):

```
record 1  GRANT    actor=governor payload_sha=c89f865d… prev=GENESIS  mac=1a87add9…
record 2  GRANT    actor=governor payload_sha=8b1025dd… prev=1a87add9… mac=6d50df3a…
record 3  GRANT    actor=governor payload_sha=2027ce63… prev=6d50df3a… mac=fde6c4da…
record 4  VERDICT  actor=aki      payload_sha=7e7e203b… prev=fde6c4da… mac=6e64ede0…
record 5  PROPOSAL actor=gaia     payload_sha=e158ef17… prev=6e64ede0… mac=ee79f13f…
record 6  DECISION actor=governor payload_sha=e925754e… prev=ee79f13f… mac=13d90936…
record 7  RECEIPT  actor=mar      payload_sha=15459f97… prev=13d90936… mac=b1cfbdbd…
record 8  VERDICT  actor=aki      payload_sha=a5ee9383… prev=b1cfbdbd… mac=63d87d48…
record 9  PROPOSAL actor=gaia     payload_sha=9cabcf38… prev=63d87d48… mac=84851add…
record 10 DECISION actor=governor payload_sha=3f0997c1… prev=84851add… mac=4cf6653c…
record 11 RECEIPT  actor=mar      payload_sha=4257bbe3… prev=4cf6653c… mac=50a7c803…
record 12 VERDICT  actor=aki      payload_sha=9fcc6c80… prev=50a7c803… mac=b30bfc5d…   (QUARANTINED)
record 13 VERDICT  actor=aki      payload_sha=3800852d… prev=b30bfc5d… mac=c72dee53…   (QUARANTINED)
record 14 MISSION  actor=agency   payload_sha=f1285c73… prev=c72dee53… mac=50c5f687…   (ABORTED)
```

Arm d: the REVOCATION is record 51, after which the ledger shows
m2's LOOKUP steps executing normally (VERDICT/PROPOSAL/DECISION/
RECEIPT, records 52–58…) and then the mission's TOOL_REVOKED record
at its CALC step — the revoked tool leaves no RECEIPT, because it
never executed.

Ledger sizes: a = 484 records, b = 548, c = 548, d = 104.
**All four chains verify** (`led_verify` → intact) at the end of the
run.

## Reproducibility

The experiment is deterministic (seeded LCGs for generation and
sabotage; no wall-clock inputs to outcomes). An earlier partial run
(killed by tooling timeout mid-arm-c) had already produced arm a/b
figures; the arm-a figures in the final run reproduce them exactly
(20 succeeded, 35 sabotaged calls, 26 corrupted missions). One real
defect was found and fixed along the way: the first verified-arm run
caught nothing because the AKI claim subject carried an arm prefix
the ground-truth records did not — AKI found no canonical record to
contradict and verified everything. The pre-flight could not see it
(it checks tools, not governance wiring); the arm-a/arm-b identity of
results exposed it instantly. Fixed by making the step uid identical
in seeding and verification; the numbers above are from the fixed
run.

## Honest limits

- The planner is deterministic; nothing here evidences learned
  planning, language understanding or generalisation. The claim is
  narrow and, within it, fully evidenced: **governed execution
  preserves integrity under corruption, scarcity and revocation,
  using only the Constitution's institutions as built.**
- AKI's catch is exactly as strong as the canonical ground truth it
  checks against. Here the key is correct by construction; in a live
  system, ground truth is itself governed knowledge (promoted
  through the same GAIA → AKI → Governor path the atoms took), and a
  poisoned canon would be a governance failure upstream, not an
  execution failure here.
- Retries are budgeted by MAR only when a step commits; a sabotaged
  attempt that never commits consumes tool calls but no budget
  units. Tool-call counts are reported alongside budget figures so
  the accounting is not hiding that.
- The 27.5% abort rate in arm b is the price of a one-retry policy
  against a 25% per-call saboteur; a second retry or step-level
  redundancy would trade budget for completion. The policy choice is
  visible in the numbers, not buried.
