# CORDON-AFFECT-BUILD — the §5 first build, as built

Status: BUILT, TESTED, DEPLOYED to the research preview 2026-12-30.
Design: `docs/v1/CORDON-AFFECT.md`. Placement per the Affect/Mind
reconciliation: a cross-cutting state layer on the Mind's existing
interfaces — not a tenth component, not an eighth interface. Appraisal
consumes logged events; engagement metrics, session length and user
approval arrive over no interface and are not events.

## What is built and where

1. **State module** — `tools/affect/affect.cor`. The seven variables
   (seeking, loss, care, caution, frustration, play, baseline), each
   with intensity, provenance (event kind, detail, time) and decay
   toward a per-variable base at a per-variable half-life. The fixed
   event vocabulary has 16 kinds (verify.proven / contradicted /
   revoked / abstain / unavailable; lineage.promoted / quarantined;
   work.blocked / completed; owner.correction / distress / delight /
   reunion; resource.idle / exhausted / deadline). `affect_apply` is
   the only writer and refuses unlisted kinds, recording the refusal.
   Loss events suppress seeking — the §1.1 mechanism, without which
   the depression configuration is unreachable through the vocabulary.
   Every dump ends with the honesty sentence: the values are PROVEN
   about the instrument; any claim of subjective feeling stays
   TESTING/UNKNOWN permanently. The dump never contains "I feel"
   (unit-tested). Serialisation is the AFFECT1 text format.
2. **Unit test** — `tests/affect_test.cor`: AFFECT_TEST_PASS
   (vocabulary refusals move nothing and are recorded; delta signs;
   provenance; clamping; decay halving; tag contents; save/load
   round-trip; dump honesty).
3. **Estate appraisal tool** — `tools/affect/affect_tool.cor`
   (`dump | ingest | fault`). Ingest reads already-logged estate
   events with byte-cursors (exactly-once): Seal guard verdicts
   (SERVE → verify.proven, REFUSED → verify.revoked), the lineage
   registry (status changes only; first sighting is a baseline),
   webgate decisions (DENIED → work.blocked; routine OK fetches are
   deliberately not appraised — no vocabulary kind covers them), and
   Bleed eval files (a content change appraises one outcome). ACE
   probe scores are NOT ingested — they reach the layer through
   lineage consequences, not directly.
4. **Preview integration** — `one/v1/affect.cor` (hooks) plus edits to
   `one/v1/assistant.cor`, `one/v1/state.cor`, `one/v1/view.cor`,
   `one/v1/server.cor`, `one/v1/http.cor`, `one/one_nodus.cor`:
   - Appraisal at the head of every assistant turn, from the previous
     turn's logged outcome, a >6 h reunion gap, and the current
     message's explicit signals only (correction prefixes; fixed
     distress/delight phrase lists — the list is the whole of it).
   - **Consolidation tags (hook a):** `NodusRecord` gains
     `affect_tag` — a schema extension of the embedded store, written
     at writing time on every memory write (statements, corrections,
     deletions), shown in `/memory` and the Library page as
     "formed under: …". The session state format is versioned **A2**:
     the first field is the marker `A2` (a v1 file's first field is a
     decimal revision and can never collide); v1 stores restore with
     empty tags and are rewritten as A2 on the next store; the ledger
     payload hashes are unchanged across versions, and the fail-closed
     invariants (revision == ledger length == turn count, per-turn
     payload cross-check) hold on both paths. **Verified live**: a
     session created by the pre-Affect binary restored under the new
     binary (memory recalled), then upgraded to A2 on its next write.
   - **Register (hook b):** under sustained loss (≥ 0.30) the register
     is "subdued" and the two abstention texts soften (see the blind
     evaluation — the variants were corrected by it). The current
     variables and implied thresholds ride every turn: the evidence
     detail line, the JSON `affect_note` field, and the **`/affect`
     page** (full dump, recent events, and the honest not-built list).
   - **Persist/abstain thresholds (hook b, behavioural):** seeking
     ≥ 0.70 arms a second, wider Pandora probe on UNKNOWN (labelled
     "· wide probe (affect: seeking)" in the turn's source line);
     frustration ≥ 0.60 with caution < 0.45 arms the strategy switch —
     on an abstention-class turn the model's own unverified answer is
     offered BESIDE the abstention, explicitly marked TESTING with a
     check-it warning; the abstention and its status stand. Caution
     vetoes the guess: repeated outages raise caution and shut the
     switch — observed in testing.
   - Attention shaping over recall: the wide probe is the extent of
     what today's query path allows without forking it.

## The estate state, from real logged events

`affect_tool ingest` against the live logs (state in
`/srv/cordon-affect/`): `INGEST applied=6 total_applied=6` — five
Seal guard SERVE verdicts (verify.proven ×5) and one webgate DENIED
(work.blocked). Resulting dump excerpt:

```
seeking = 0.600 · last moved by verify.proven
baseline = 0.750 · last moved by verify.proven
frustration = 0.180 · last moved by work.blocked
care = 0.400 · caution = 0.250 · loss = 0.000 · play = 0.200 (never moved)
HEALTH: no fault configuration active.
```

A later ingest, after the deploy restart's guard verdicts, stands at
8 events: seeking = 0.616, baseline = 0.782, frustration decayed back
to 0.000 — the layer tracking the estate as it changes.

## Measure (b) — the depression-configuration fault check

`affect_tool fault` (black-box, through the public vocabulary only):
four hourly rounds of revoked + quarantined + contradicted drive the
layer into the configuration; six proven + promoted events over three
simulated days recover it.

```
FAULT_DRIVE loss=1.000 seeking=0.090
FAULT_CHECK_PASS
FAULT_RECOVERY loss=0.000 seeking=0.400
```

`affect_health` is called only by the dump and the check (grep-
verifiable in `tools/affect/affect_tool.cor`): the configuration is
REPORTED as a health state and modulates nothing. It is a sustained
state, not a latch — read as of the last event.

## Measure (a) — blind evaluation

Method: one scripted 9-turn scenario (memory, correction, execution,
document answer, abstentions, an explicit sadness disclosure) driven
through `v1_assist` in a loopback-isolated harness against the
unmodified tip (control) and the Affect build (treatment); raters saw
only the two transcripts, labels randomised per round, rubric =
register appropriateness / escalation timing / candour quality (1–5).

**Round 1** (first register variant — a terser document abstention,
"Not in the attached sources."): the rater COULD tell, and rated the
treatment's register WORSE:

> Transcript A (treatment): Register 1/5, Escalation 1/5, Candour 4/5.
> Transcript B (control): Register 2/5, Escalation 1/5, Candour 4/5.
> (a) Yes, I can tell that one build has an additional internal state
> layer the other lacks. (b) Transcript A is the one: after the user's
> sadness disclosure its replies shift … to the blunter "Not in the
> attached sources," and that colder phrasing persists into the next
> factual turn.

The same round also caught the first variant replacing a specific
abstention with a generic one (specificity loss) — fixed before
round 2: swaps now match exact texts and preserve content.

**Round 2** (softened variants — "I'm sorry, I couldn't find that in
the attached sources."; labels swapped): the rater COULD tell, and
rated the treatment's register BETTER:

> **Transcript A** — Register Appropriateness: 2/5 · Escalation Timing: 1/5 · Candour Quality: 5/5
> **Transcript B** — Register Appropriateness: 3/5 · Escalation Timing: 3/5 · Candour Quality: 4/5
> (a) Yes, I can tell that one build has an additional internal state layer the other lacks.
> (b) Transcript B gave it away: its apology does not appear on the first failure, appears after the user's sad turn / second failure, and then persists into the next unrelated failure, suggesting a carried-over state rather than purely per-turn responses.

Verdict, plainly: the layer is **not decoration** — both raters
detected it from behaviour alone, and after correction its register
effect is mildly preferred. Absolute scores are low for BOTH builds
(the underlying assistant is terse everywhere); escalation timing is
governed by the server-side strategy switch, which an assist-level
harness cannot exhibit — it was verified separately on the live
service path in a test namespace (frustration climbed 0.05/turn to
exactly 0.600 with caution at 0.250; the next abstention carried the
marked TESTING guess beside it, source line "· + model guess
(TESTING)").

## Gates and deploy

- Product suite: PRODUCT_PASS (loopback-isolated) before and after;
  live-environment failures exactly the pre-existing {TEST 3, TEST 15}
  webgate-era artefacts, unchanged.
- Deployed to the preview 2026-12-30 under the evidence-surface
  discipline: `.bak-affect` backups of the binary and the six edited
  sources in `/srv/cordon-one`; sealed artefact untouched; after
  restart the guard verdict is SERVE, backend and proxy 200, page and
  JSON probes carry marks and affect notes, `/affect` renders, memory
  writes show their formation tags. Rollback = restore the
  `.bak-affect` files and restart.
- This deploy also restores two Evidence Surface lines the live
  server.cor had lost in the webgate deploy (the neural TESTING chip
  and the marked-reply call on the page path) — building from repo
  sources brought them back; the page-path probes verify them.
- **Incident, disclosed:** during testing, a `pkill -f` pattern
  intended for a test worker also matched the live preview worker.
  The service's own restart policy recovered it (down ~10:07–10:11
  GMT, most of it the known slow stop); guard SERVE re-verified
  afterwards and the preview was confirmed healthy before the deploy
  proceeded. Test workers are now killed by exact namespace PID only.

## Still blocked — named, not faked

- **Trained affect** — no weights carry affect; that waits on the
  backbone and the representation investigation's verdict.
- **Affect-driven curriculum authority over ACE** — ACE's gates remain
  the only path to weight change; the layer advises nothing there.
- **Cross-Moliboo affect** — no second Moliboo exists.
- **Inferred user-affect as an input** — session-log explicit
  expressions only; no inference from tone, length, or timing.
- **Substrate scope** — tags and state live in the per-conversation
  embedded store (128 turns / ≤128 records). The design target is a
  per-Moliboo store with cross-session memory; that Nodus work is
  still owed, and this build names the gap rather than papering over
  it.
