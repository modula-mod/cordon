# Answer Rendering Engine — design (Engines Programme, engine 3)

Programme: `ENGINES-PROGRAMME.md` §Engine 3 (proposals:
`ENGINES-TO-CONSIDER.md` #3). Approved by Andrei 2026-12-30 22:56
("Do them"); parallel build authorised 2026-12-30 23:00 ("Go them
all") — each engine in its own clone on its own branch. This build
therefore runs on branch `engines/rendering` in
`/root/cordon-engines/rendering`, against the Stage 1 interfaces as
built at `55285ea`. Everything EXPERIMENTAL; lineage and main
untouched; nothing live.

## 1. Purpose

Stage 1 renders by fixed rule inside the executor: a decimal integer,
"T + O" for EXPAND, the estate's word forms for NUMBER_TO_WORDS. That
rendering is correct and barely language. The failure this engine
exists to kill: a correct execution surfaced as a bare number or a
wrong-register fragment, where the question asked for a sentence —
the standing example is a question answered "40" with no statement of
what 40 is. The Rendering Engine turns an executed result plus its
evidence into a natural answer in the preview's established register,
with the Bleed mark and the citation attached, and it never lets
fluency touch the facts: the executed value, its mark and its
provenance pass through exactly, or the engine falls back to the
plain executed form and says so.

## 2. Interfaces (as built against Stage 1 @ 55285ea)

**Consumes** — from `tools/controller/ctrl_lib.cor`, unmodified:
- the execution record: operation code, bound arguments
  (`a1`, `a2`, `phrase`), and `CExec { ok, value, text }` from
  `ctrl_exec`;
- the reproduction bundle string from `ctrl_bundle`
  (`OP(a1,a2,phrase)=text|checker=ctrl-aki-1`) and its digest
  `ctrl_fnv(bundle)` — the citation;
- the claim's mark, from `ctrl_bleed_check` over the bare rendering:
  PROVEN or CONTRADICTED. NO-CLAIM arrives as the absence of an
  execution (selector abstained, binding failed, operation out of
  vocabulary, execution failed) with a reason code.

**Provides**:
- `rnd_render(...) -> RRender { ok, text, via }` — the user-surface
  answer (§3). `via` records TEMPLATE, FALLBACK or REFUSED so every
  output is accountable for how it was produced.
- `rnd_parse(text, op) -> (found, value, text)` — the round-trip
  reader: extracts the claimed value (and, for EXPAND /
  NUMBER_TO_WORDS, the claimed text) from a rendered answer's claim
  sentence alone. This is the hook Bleed's re-render-and-compare
  check (Stage 1 design §2, stage 4) extends through: a rendering
  that does not round-trip to the executed value fails the claim.
- `rnd_render_noclaim(reason) -> string` — the honest abstention
  (§4).

**Boundary.** CONTRADICTED never reaches rendering: the renderer
refuses it (empty text, `via = REFUSED`) and the refusal is the
record. NO-CLAIM is rendered as an honest statement that there is no
answer, never as a gap filled with generated text. The neural core's
free generation is not a rendering fallback, anywhere.

## 3. The rendered form (the preview's register)

The Evidence Surface (docs/v1/EVIDENCE-SURFACE.md) shows every answer
opening with the Bleed mark as an inline chip plus a quiet
source-kind label, with the citation/reproduction reference in the
evidence detail. The engine's text form mirrors that register
exactly:

```
PROVEN · AKI execution — <claim sentence> [evidence: <bundle> · digest <fnv>]
```

- The mark is the exact Bleed vocabulary token, first, never a
  synonym.
- The source-kind label for every hybrid execution is
  `AKI execution`.
- The evidence bracket carries the reproduction bundle verbatim and
  its digest — the citation from which the claim re-derives.

**Claim sentences.** One template per operation, built only from the
bundle (operation + bound arguments + executed result). Template
discipline: the executed value is always the **last** numeric token
of the claim sentence (for NUMBER_TO_WORDS, the trailing word phrase;
for EXPAND, the trailing "T + O"), which is what makes the
round-trip parse a real check rather than a courtesy.

| op | template |
|---|---|
| DIGIT_AT(N, p) | `In N, the <place> digit is V.` |
| PLACE_VALUE(N, p) | `In N, the <place> digit is worth V.` |
| WORTH(N, D) | `In N, the digit D is worth V.` |
| ASSEMBLE(a, b), b ≠ 0 | `a and b make V.` |
| ASSEMBLE(a, 0) | `The number is V.` |
| COMPOSE(t, o) | `t tens and o ones make V.` |
| MISSING_PART(N, k) | `N take away k leaves V.` |
| EXPAND(N) | `N in expanded form is T + O.` |
| WORDS_TO_NUMBER(phrase) | `<phrase> in digits is V.` |
| NUMBER_TO_WORDS(N) | `N in words is <words>.` |
| ADD_TEN(N, +1) | `Ten more than N is V.` |
| ADD_TEN(N, −1) | `Ten less than N is V.` |
| ROUND_TEN(N) | `N rounded to the nearest ten is V.` |
| ADD(A, B) | `A + B = V.` |

Place names: 0 ones, 1 tens, 2 hundreds, 3 thousands,
4 ten-thousands. A shape outside a template's faithful domain —
a place beyond the named range, a COMPOSE ones-count above 9,
a WORTH whose phrasing would misstate the bundle — is not forced
through the template: the engine emits the **fallback** form,
`<mark> · AKI execution — <bare executed text> [evidence: ...]`
with `via = FALLBACK` recorded. The fallback states the executed
form plainly; it never invents phrasing it cannot keep faithful.

## 4. NO-CLAIM rendering

Fixed form, with a reason phrase drawn from a closed set (selector
abstained / outside the operations known / a needed number could not
be read / the operation could not be carried out):

```
NO-CLAIM — I can't do that one yet (<reason>). Nothing was executed, so there is no answer to show.
```

The claim area is digit-free by construction: an abstention cannot
state a value, and the audit (§5) checks that mechanically.

## 5. Acceptance bars — registered before building

- **B1 · Faithfulness audit (100% required).** Every rendered answer
  — over (a) all oracle executions of the sealed matrix (fit, gen,
  phr1, phr2, carry; 300 items) and the router path over the same
  sets, and (b) generated cases per operation (≥ 10,000 per
  operation over its domain, mirroring the Stage 1 ops harness; the
  two word operations over their full 100-value domain, the same
  disclosed deviation as Stage 1) — is checked mechanically against
  its execution record: the value recovered by `rnd_parse` equals
  the executed value, the mark token in the text equals the record's
  mark, and the bundle string + digest in the evidence bracket equal
  the record's bundle + digest. Any mismatch is a defect, named.
- **B2 · Round-trip (100%).** Every rendered claim answer on the
  sealed sets parses back to exactly the executed text/value.
  (B1's value check is this, run everywhere; B2 states it as the
  Bleed-facing property.)
- **B3 · No regression (item-for-item).** FINAL CORRECTNESS with
  engine rendering (round-trip value vs the item's expected answer)
  ≥ Stage 1 fixed-rule rendering (bare text vs expected) on every
  sealed set, for both the oracle and router paths. Any item lost to
  rendering is a defect, named in the results doc.
- **B4 · Bleed integrity.** CONTRADICTED inputs refused = 100%
  (synthetic check); NO-CLAIM rendered as a claim = 0; NO-CLAIM texts
  containing a digit = 0. Code sets (code-fit, code-var) run through
  the eval as OOV: every item must surface as NO-CLAIM, none as a
  claim.
- **B5 · Blind fluency sample.** ≥ 40 paired samples (same execution,
  bare answer vs rendered answer), drawn stratified across the sealed
  sets' families, presented blind as A/B with order randomised by a
  fixed-seed LCG; the key is written to a separate file before
  scoring and opened only after scores are recorded. Rubric per
  answer, one point each: (Q) read alone, it unambiguously answers
  the question that was asked; (V) the value is stated in the form
  the question asked for (digits / words / expanded / place
  statement); (E) the evidence is shown (mark + reproduction
  reference). Reported: per-criterion and total aggregates for bare
  vs rendered, and win/tie/loss per pair. Disclosed limitation: the
  scorer is the engine's author, scoring blind in form only; B1–B4
  are the hard evidence, B5 is indicative.
- **Gate G3 (programme).** Zero rendering-introduced correctness
  loss on the full sealed matrix (B3 at no-loss) — plus the
  captured-conversation rubric of the programme spec. Divergence,
  recorded honestly: the ≥20-conversation rubric runs against the
  interactive artefact, whose ask path does not route through this
  engine in this build (integrating it is a serving-adjacent change
  to Stage 1's tool, out of this build's scope). This build
  substitutes B5 as its fluency evidence and records the
  artefact-routed conversation run as the G3 remainder, owed when
  the engine is integrated into the artefact.

## 6. Non-goals

No generative paraphrase; rendering is template- and grammar-driven
from the bundle, in Cordon. No tone or personality work (Affect's
surface; its evidence-equivalence invariant binds here — rendering
may change how an answer reads, never what it claims). No changes to
`tools/controller/` — its interfaces are consumed as built. No
serving integration. No new operations, no vocabulary change.

## 7. Divergences from the programme spec, recorded

1. **Parallel build.** The spec's sequencing rules 1–2 (Stage 1
   lands first; one builder in the tree) are superseded for this
   build by Andrei's 2026-12-30 23:00 instruction ("Go them all",
   parallel clones, own branches). Interfaces are taken from the
   Stage 1 design doc and the tools as built at 55285ea; Stage 1's
   later commits are not chased.
2. **Conversation rubric.** See B5/G3 above: blind-scored sample
   substituted; artefact conversation run recorded as owed.
