# The Failure-Feedback Loop — Engine 4 results

Engines Programme, Engine 4. Design: `docs/v1/FEEDBACK-LOOP.md`
(committed before the build, per programme rule). Implementation:
branch `engines/feedback`, the `fb_*` section and `evalfb`
subcommand in `tools/controller/controller.cor` (pure additions;
Stage 1's functions unmodified), fixtures record in
`tools/controller/feedback_fixtures.md`. Everything
EXPERIMENTAL; lineage unmoved; nothing live. Run artefacts:
`/root/cordon-diagnosis/runs/engines/feedback/` (rows in
`results/`, traces in `traces/`, summaries in `logs/matrix.log`).

## What was built

`evalfb` runs Stage 1's learned cycle (select → bind → execute →
Bleed-check) and, on a *detected* first-attempt failure —
BINDFAIL, EXECFAIL, or CONTRADICTED — constructs exactly one
re-selection (K = 1) that differs from the excluded first
selection in operation or binding, and executes it as a full new
cycle with its own Bleed check. Candidates come only from the
selector's own head distributions: runner-up NUM decodings of a
span slot and the flipped PLACE value (family A), or an
alternative operation whose OP-head probability is ≥ τ (family
B) — τ is never relaxed, and an abstention is never retried.
Exhaustion ends as NO-CLAIM, recorded as a loop-exhausted
abstention. Every loop entry is written to a per-item trace.

**Control verification.** The no-loop control is not a
re-implementation: `evalfb`'s first attempt *is* Stage 1's
`ctrl_predict` path, and its per-item first-attempt columns are
byte-identical to Stage 1's recorded rows on all 14 set/head
combinations (verified by diff, before and after the loop was
added; the unmodified controller rebuilt from this tree also
reproduced all 14 files exactly). The loop's binder mirror
(`fb_bind` with no forcing) reproduced the first attempt's
binding on every bound item: `mirror_mismatch=0` in every run.

## With / without the loop — FINAL CORRECTNESS

Learned selector, Stage 1's sealed matrix. a2a heads are the
registered primary; s2400 is the comparison. Both carry τ = 0.7.

**a2a (primary)**

| set | n | without | with | retries | recovered-correct | recovered-wrong | still-failed |
|---|---|---|---|---|---|---|---|
| fit | 60 | 59 | 59 | 0 | 0 | 0 | 0 |
| gen | 60 | 50 | 50 | 1 | 0 | 0 | 1 |
| phr1 | 60 | 0 | 0 | 0 | 0 | 0 | 0 |
| phr2 | 60 | 3 | **4** | 7 | 1 | 0 | 6 |
| carry | 60 | 32 | 32 | 0 | 0 | 0 | 0 |
| code-fit | 15 | 0 | 0 | 0 | 0 | 0 | 0 |
| code-var | 16 | 0 | 0 | 0 | 0 | 0 | 0 |
| **total** | 331 | **144** | **145** | 8 | 1 | 0 | 7 |

**s2400 (comparison)**

| set | n | without | with | retries | recovered-correct | recovered-wrong | still-failed |
|---|---|---|---|---|---|---|---|
| fit | 60 | 59 | **60** | 1 | 1 | 0 | 0 |
| gen | 60 | 52 | 52 | 1 | 0 | 0 | 1 |
| phr1 | 60 | 8 | 8 | 0 | 0 | 0 | 0 |
| phr2 | 60 | 1 | 1 | 10 | 0 | 0 | 10 |
| carry | 60 | 0 | 0 | 0 | 0 | 0 | 0 |
| code-fit | 15 | 0 | 0 | 0 | 0 | 0 | 0 |
| code-var | 16 | 0 | 0 | 0 | 0 | 0 | 0 |
| **total** | 331 | **120** | **121** | 12 | 1 | 0 | 11 |

Combined: 264 → 266 of 662. Harm = 0 on every set (asserted per
item; the loop never fires on a PROVEN first attempt).
Loop-exhausted abstentions: 18 (7 a2a, 11 s2400), reported
separately from first-attempt abstentions (112 a2a, 145 s2400)
throughout the run logs.

## The failure landscape the loop actually faced

The loop can only act on failures the pipeline can *detect*.
Across the 662 items: 257 ended in first-attempt abstention
(never retried — retrying would relax τ), 121 were
wrong-but-PROVEN claims (a self-consistent execution of a wrong
selection; no failure signal exists, and the loop is blind to
them by construction), and exactly **20 were detected execution
failures** — every one a MISSING_PART whose decoded known part
exceeded the whole (e.g. "3 groups of ten" decoded as 43 →
known 430 > 34). BINDFAIL and CONTRADICTED never occurred in
this matrix; family B (alternative operation) was never
admissible, because at τ = 0.7 no second OP class can reach the
threshold alongside the selected one. Every retry was therefore
a family-A binding alternative: the NUM heads' runner-up
decoding of the known part. The recurring first-attempt defect
is a tens-digit mis-decode of that span; the runner-up decoding
is the right *shape* of correction, but it carried the true
value in only 2 of the 20 cases — the alternative distribution
is usually still wrong, merely less impossible (18 retries were
refused by the executor again, ending in honest NO-CLAIM rather
than a forced answer).

## Two unedited traces

Copied verbatim from `traces/a2a-phr2-trace.txt`.

Recovery (phr2, item 28):

```
ITEM 28 set=phr2 family=ph2_left_over
PROMPT: User: 34 = 3 groups of ten + __ ones. What belongs in the blank?
Assistant: 
FIRST: op=MISSING_PART a1=34 a2=430 prob=0.8462846956855866 -> EXECFAIL
EXCLUDED: MISSING_PART(34,430)
RETRY: kind=bind-alt op=MISSING_PART a1=34 a2=30 score=0.09954234395032058
RETRY-EXEC: ok=1 text=4 mark=PROVEN
EXPECTED: 4
OUTCOME: recovered-correct
```

Honest abstention after the retry (phr2, item 1):

```
ITEM 1 set=phr2 family=ph2_left_over
PROMPT: User: 11 = 1 groups of ten + __ ones. What belongs in the blank?
Assistant: 
FIRST: op=MISSING_PART a1=11 a2=110 prob=0.7474655854401069 -> EXECFAIL
EXCLUDED: MISSING_PART(11,110)
RETRY: kind=bind-alt op=MISSING_PART a1=11 a2=100 score=0.17249899770876445
RETRY-EXEC: ok=0 (executor refused)
EXPECTED: 1
OUTCOME: still-failed
```

## Gate verdict and recommendation

Registered gate (design doc §6, from the programme spec):
recovery rate > 0 with harm = 0, and FINAL CORRECTNESS with the
loop ≥ without it on every set, with at least one set strictly
improved; and recovered-wrong must not exceed recovered-correct.

- Recovery rate: 2 of 20 retries recovered (a2a 1/8, s2400 1/12) — **> 0** ✓
- Harm: **0** on all 14 runs ✓
- With ≥ without on **every** set, both head sets ✓; strictly
  improved on **two** sets (a2a phr2 3→4; s2400 fit 59→60) ✓
- Recovered-wrong **0** ≤ recovered-correct **2** ✓

**Recommendation: KEEP the loop** — the gate passes on its
registered terms, and the loop's honesty record is clean: in 20
retries it minted zero false claims; every unrecovered failure
ended in an explicit NO-CLAIM. The scale must be stated as
plainly as the verdict: the net gain is **+1 item per head set**
(+2 of 662 combined). The loop is a sound, cheap mechanism whose
reachable surface on Stage 1's failure distribution is small —
3.0% of items — because Stage 1's failures are overwhelmingly
abstentions and undetectable wrong claims, not execution
failures. Its value is expected to grow where failures are more
often detectable: in composition, where a mid-plan step can fail
execution and a verified intermediate can be re-selected against.
That measurement belongs to the Planner's gate (G2) and is owed
at integration; it is not claimed here.

## Limitations and divergences, recorded

- **Blindness to wrong-but-PROVEN claims** (121 of 662 items) is
  structural: Bleed reproduction verifies that a claim follows
  from its bundle, not that the selection was right. No
  execution-side loop can see these; only selection accuracy
  improvements (or a second, independent selection signal) can.
- **Abstention is out of reach by design.** 257 items abstained;
  the loop's discipline forbids the only move that could touch
  them (re-selecting below τ). Whether τ itself is well-set is
  Engine 5's question, not this engine's.
- **Unmeasured classes.** BINDFAIL and CONTRADICTED never
  occurred in this matrix, and family B never fired; those code
  paths are implemented and mirror-checked but carry no
  measurement. They are reported as unmeasured, not as working.
- **Composition not measured here.** The spec's acceptance sets
  name the composition sets alongside the sealed matrix; in the
  parallel programme the two-cycle path is the Planner's build
  surface, and this engine's composition measurement is taken at
  integration with G2 (design doc §2, §7).
- **Stage 1 divergence.** At this engine's clone tip (5c8ac39),
  Stage 1's results document was not yet committed; the
  measurement uses Stage 1's run artefacts (dumps, heads,
  labels, per-item rows in `/root/cordon-diagnosis/runs/ctrl/`),
  which the rebuilt controller reproduced exactly. If Stage 1's
  published numbers differ from those artefacts, the sealed-set
  measurement is re-taken at integration.
