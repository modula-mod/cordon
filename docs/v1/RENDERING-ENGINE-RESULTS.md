# Answer Rendering Engine — results (Engines Programme, engine 3)

Built on branch `engines/rendering` (clone
`/root/cordon-engines/rendering`, base `55285ea`), against the Stage 1
interfaces as built at that commit. Design and pre-registered bars:
`docs/v1/RENDERING-ENGINE.md`. Evidence:
`tools/rendering/rendering_fixtures.md` and
`/root/cordon-diagnosis/runs/engines/results/`. Everything
EXPERIMENTAL; lineage, main and the live preview untouched.

## What was built

`tools/rendering/render_lib.cor` — a template/grammar renderer over
Stage 1 execution records. For a PROVEN execution it emits the
preview-register form — mark chip first, source-kind label, claim
sentence, evidence bracket carrying the reproduction bundle verbatim
plus its digest:

```
PROVEN · AKI execution — In 38, the digit 8 is worth 8. [evidence: WORTH(38,8,)=8|checker=ctrl-aki-1 · digest 45356115997]
```

One claim-sentence template per operation, built only from the
bundle (operation + bound arguments + executed result), with the
executed value always in the mechanically recoverable tail position.
Shapes outside a template's faithful domain render the plain
executed form instead (recorded `via = FALLBACK`) — the engine never
invents phrasing it cannot keep faithful. CONTRADICTED and any
non-PROVEN mark are refused outright; NO-CLAIM renders a fixed,
digit-free abstention ("I can't do that one yet: …"). The library
also provides `rnd_parse`, the round-trip reader Bleed's
re-render-and-compare extends through.

`tools/rendering/rendering.cor` — the driver: `cases` (generated-case
audit), `eval` (sealed-set evaluation on a selection path), `sample`
(blind fluency sample), `demo`, `selftest` (refusal checks).

## Before / after — unedited, same executions

```
QUESTION: In the number 38, how much is the 8 worth?
BARE:     8
RENDERED: PROVEN · AKI execution — In 38, the digit 8 is worth 8. [evidence: WORTH(38,8,)=8|checker=ctrl-aki-1 · digest 45356115997]

QUESTION: Write sixty-two in digits.
BARE:     62
RENDERED: PROVEN · AKI execution — sixty-two in digits is 62. [evidence: WORDS_TO_NUMBER(62,0,sixty-two)=62|checker=ctrl-aki-1 · digest 9526732495]

QUESTION: Write 27 in expanded form.
BARE:     20 + 7
RENDERED: PROVEN · AKI execution — 27 in expanded form is 20 + 7. [evidence: EXPAND(27,0,)=20 + 7|checker=ctrl-aki-1 · digest 49200905803]

QUESTION: Spell the number 12 in words.
BARE:     twelve
RENDERED: PROVEN · AKI execution — 12 in words is twelve. [evidence: NUMBER_TO_WORDS(12,0,)=twelve|checker=ctrl-aki-1 · digest 47709108529]

QUESTION: Define lower_by(x: i64) -> i64 in Cordon. Multiply x by 4 then add 40.   (code set — out of vocabulary)
BARE:     (no executed answer)
RENDERED: NO-CLAIM — I can't do that one yet: the question is outside the operations I know. Nothing was executed, so there is no answer to show.

QUESTION: A number has 3 tens and 15 ones. What number is it? (generated fallback case)
BARE:     45
RENDERED: PROVEN · AKI execution — 45 [evidence: COMPOSE(3,15,)=45|checker=ctrl-aki-1 · digest 64327459366]
```

Full demo output: `results/demo.txt` in the run dir.

## Verdict against the registered bars

- **B1 · Faithfulness audit — PASS at 100%.** Generated cases:
  100,200 cases, 100,195 executions rendered (96,863 template +
  3,332 fallback), **0 audit failures, 0 Bleed failures** — every
  rendered answer's parsed value, mark token, bundle string and
  digest mechanically equal to its execution record, and every
  re-render deterministic. (5 ADD_TEN cases fail execution itself —
  ten-less below 10 — and are correctly never rendered.) Sealed
  sets: 0 audit failures on all 600 path-rows (below).
- **B2 · Round-trip — PASS at 100%.** Every rendered claim on the
  sealed sets and in the generated cases parses back to exactly the
  executed text/value.
- **B3 · No regression — PASS, zero loss.** FINAL CORRECTNESS,
  oracle and router paths alike, identical item-for-item before and
  after rendering: fit 60/60, gen 60/60, phr1 60/60, phr2 60/60,
  carry 60/60 — rendered_correct = bare_correct on every set, **lost
  = 0 everywhere**. (These are oracle/router executions; the learned
  path's scores are Stage 1's to report — rendering is downstream of
  selection and changes none of them, which is the point of the bar.)
- **B4 · Bleed integrity — PASS.** `selftest` fails=0: CONTRADICTED,
  TESTING, failed executions and OOV inputs are all refused as
  claims; all five NO-CLAIM reason forms audit clean and yield no
  parseable claim. Code sets through the eval: code-fit 15/15 and
  code-var 16/16 surface as NO-CLAIM, **none rendered as a claim**;
  CONTRADICTED on the system's own execution: 0 across all runs.
- **B5 · Blind fluency sample — PASS, with disclosed limits.** 48
  pairs (14 families, fit/gen/phr1/phr2), scores recorded and
  sha-sealed (`bc44aff3…`) before the key was opened. Aggregates:
  rendered **144/144** (Q 48/48, V 48/48, E 48/48) vs bare **90/144**
  (Q 42/48, V 48/48, E 0/48); per pair: rendered wins 48, ties 0,
  losses 0. The bare answers' Q losses are exactly the documented
  ambiguity: ones-place worth/value items where the digit and its
  value coincide (pairs 15, 17, 28, 29, 40, 48) — a bare "8" cannot
  say whether it is the digit or its worth; the rendered sentence
  can. Limits, stated plainly: the scorer is the engine's author,
  blind in form only (the E criterion makes the rendered side
  recognisable), and the A/B assignment alternates strictly (the
  sample LCG's low bit has period 2), so the draw is weaker than a
  true randomisation. B5 is indicative; B1–B4 are the hard evidence.

## Defect found and fixed

The blind sample caught a fluency defect no mechanical bar can see:
COMPOSE rendered "1 tens and 7 ones" for a count of one. Fixed in
the template (singular "ten"/"one" at a count of exactly one) —
a grammar fix that changed no rubric score and no mechanical
result; cases + oracle eval were re-run after the fix and are
identical to the pre-fix runs. The sample was not re-scored.

## Gate G3 status

**Mechanical half: PASS** — zero rendering-introduced correctness
loss on the full sealed matrix (B3). **Conversation half: OWED** —
the programme's ≥20-conversation rubric runs against the interactive
artefact, whose ask path does not route through this engine in this
build; integrating it is a change to Stage 1's tool and out of this
build's scope (recorded as a divergence in the design doc). G3 is
therefore reported as **conditionally passed on this engine's own
evidence, with the artefact-routed conversation run outstanding** —
the gate completes when the engine is integrated into the artefact
and the conversations are captured there.

## Divergences and limits

- Built in parallel under Andrei's 2026-12-30 23:00 instruction,
  not after Engines 1–2 as the programme spec sequenced; interfaces
  taken from Stage 1's design + tools at 55285ea, later Stage 1
  commits not chased.
- Rendering covers the 12-operation vocabulary only; everything
  else is NO-CLAIM by design. The register is the preview's text
  form of the Evidence Surface; no serving integration was made.
- The renderer phrases from the bundle alone (it does not read the
  question). Where two question forms share one operation (e.g.
  DIGIT_AT for "which digit" and "how many"), one canonical sentence
  serves both — verified unambiguous in the sample, but a
  question-aware phrasing variant is future work, not this build.
