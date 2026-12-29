# Pandora Enhancement — the derived layer

Workstream C, Pandora Phase 2 (2026-12-29). Companion to
`docs/PANDORA-DB-API.md` and `docs/PANDORA-DB-CHANGELOG.md`.

## What this is

**This derived layer is the semantic layer of Pandora Compress**
(Workstream E). Pandora Compress is one system with two layers:

| Layer | Content | Loss | Citation |
|---|---|---|---|
| Lossless | the original sources, CAP-packed, byte-identical, paged | none | **the only cited source of truth** |
| Semantic (this doc) | glosses, tags, summaries, cross-source links derived from the originals | lossy by design | **never cited, never quoted as the source** |

Two-layer discipline:

- Originals are **never modified**. The enhancement pipeline reads
  `/srv/pandora-db/data/` and writes only to the derived store.
  Original hashes are recorded before and after every pipeline run.
- Every semantic artefact **points at** a lossless original (exact chunk
  id `source:ord`, or atom id `w1913:loc:concept`) and carries its
  provenance: source id, source title, and **era**. Historical sources
  are historical knowledge, not modern authority; a period claim
  modernised into a present-day fact is a defect, not an enhancement.
- Derived data may guide **ranking and retrieval**, and may be shown to
  a user **clearly labelled as an enhancement**. It may never be quoted
  as the source, never merged into source text, and never served by the
  read-only Pandora DB service in place of a source excerpt.

## The four states (doctrine, Andrei 2026-12-29)

UNKNOWN, UNVERIFIED, UNAVAILABLE and DENIED are four different states:

- **UNKNOWN** — no evidence found (the service answered; nothing there).
- **UNVERIFIED** — evidence exists but is not proven.
- **UNAVAILABLE** — the service/source could not be reached.
- **DENIED** — policy or permission refused.

Applied to this layer: a derived artefact is **UNVERIFIED from the
moment of generation** until it passes **all** admission gates.
Artefacts that pass are stored with `state: "VERIFIED-BY-GATES"` and
their gate results attached — that means "passed the automated gates
below", **not** "verified source truth"; the source remains the
original chunk, and only the original may be cited. Artefacts that fail
any gate are stored separately with `state: "DENIED"` and the failing
reasons. Pre-gate UNVERIFIED artefacts exist only in pipeline memory
and are never written to the store in that state. A transport failure
while generating or measuring is UNAVAILABLE, never UNKNOWN, and an
empty probe result is UNKNOWN, never a licence to guess.

## Artefact types

- `gloss` — a modern-English restatement of an archaic or dense
  passage, written in vocabulary the source itself supports.
- `tags` — topic/entity terms taken from the chunk (or its source
  title / headword), stored as surface words.
- `summary` — a short factual summary; in this slice, extractive
  (a sentence selected from the chunk itself), so it cannot introduce
  unsupported content.
- `link` — a cross-source link: the same concept attested in two
  different sources/eras, stored once per side, pointing at the other
  chunk id. Links say "compare, do not merge".

## Storage format

Derived store (live): `/srv/pandora-db/derived/` —
`artefacts.jsonl` (admitted), `rejected.jsonl` (DENIED, with reasons),
`MANIFEST.md` (counts + storage accounting). A copy of the admitted and
rejected files is committed in this repo under `derived/` so the layer
is reproducible and reviewable without the host.

One JSON object per line:

```json
{"id":"enh-0001","type":"gloss","ref":"pg147:2458","source":"pg147",
 "era":"18th c.","title":"Common Sense (Paine)","text":"...",
 "enhancer":"matei-offline/1","state":"VERIFIED-BY-GATES","gates":"abcd-pass"}
```

`ref` is the exact source chunk id (passages) or atom id (Webster
senses). `era` is copied from `sources.txt`, never invented.

## The pluggable enhancer interface

```
enhance(ref, source_text, source_id, era, title) -> [{type, text}]
```

The enhancer proposes; the gates dispose. Today's enhancer is offline
AI generation by Matei-side workers (`enhancer: "matei-offline/1"`,
glosses hand-authored from the source texts, summaries extractive,
tags selected from source terms). A future Cordon model can take the
enhancer role through the **same interface and the same gates** — the
gate code does not know or care who generated an artefact, and the
`enhancer` field is versioned so a change of generator is visible in
the data.

Pipeline: `tools/pandora_enhance.py` (offline batch driver; a script,
not `.cor`, because it never runs in the service path — anything
service-facing in this repo stays Cordon; see the module docstring).
It selects the slice, generates, gates, and writes the store. The live
service is not restarted and its behaviour is not changed by this
workstream.

## Admission gates (all automated, all hard)

- **(a) Provenance** — every artefact's `ref` must resolve to an exact
  existing chunk id or atom id.
- **(b) No new facts** — no date, number, or proper name may appear in
  an artefact unless it appears in its source chunk (atom artefacts:
  the entry's senses + synonyms). Chunk/atom references inside link
  text are pointers, not content claims, and are stripped before this
  check. Source matching is case-insensitive, including ALL-CAPS
  source text.
- **(c) Term overlap** — for `gloss`/`summary`, ≥ 60% of the
  artefact's distinct content stems (lowercase words ≥ 4 chars, minus
  stopwords, light suffix stemming) must occur in the source. For
  `tags`, ≥ 90% must occur in the source, its title, or the headword.
  The 0.60 gloss threshold is a floor, not a target: authored glosses
  in this slice were written to reuse source vocabulary, and the one
  gloss that over-reached its chunk was caught in audit (see below),
  not by this gate — the gate is necessary, not sufficient.
- **(d) Eval exclusion** — no artefact may derive from or resemble the
  frozen corpora (`heldout` sha256 `1fbc3321…`, `audit` sha256
  `410064df…`): any shared 8-word shingle with either corpus is a
  rejection. The Pandora corpus contains neither book (verified at DB
  build time and re-verified by this gate on every artefact).

## Slice selection (evidence, not coverage)

The query log (`/srv/pandora-db/logs/queries.jsonl`, 793 entries) is
dominated by the v1 probe set (~×20 each) plus preview traffic. The
bounded slice is therefore: the 16 most-queried Webster terms, the
passage chunks behind the 16 passage probes (located by their verified
expected substrings) plus their immediate neighbours, the extra
logged topics (Nightingale/nursing, natural selection, Meditations),
and cross-source links among them. A few hundred artefacts, not
thousands: quality over coverage.

Result of the first run: **221 generated → 218 admitted, 3 DENIED**
(1 tag set with a stem-fragment mismatch; 2 glosses introducing a
proper name — "Federalist", "Honour" — absent from their chunk; the
gates working as designed). An earlier generation batch had 35
rejections, mostly unattested author names in glosses; those glosses
were rewritten to source-supported wording and re-gated.

## Audit

A random sample of 32 admitted artefacts (seed 20261229) was re-read
against their source chunks by the enhancer. **Defect rate: 1/32
(3.1%).** The one defect: the gloss on `pg1228:22372` (a contents-page
chunk) states that natural selection "preserves what varies
favourably in the struggle for life" — true to Darwin's doctrine and
to neighbouring chunks, but **not supported by that chunk itself**,
so as a gloss *of that chunk* it is misleading. It remains in the
store as a recorded audit finding; the fix (re-gloss from the
chapter-3 text chunk or drop the sentence) is a follow-up, not a
silent edit. No era-distorting defects were found: period claims stay
in period wording, and era labels travel with every artefact.

## Measurement (v1 probes, test harness only)

`tools/pandora_derived_probe.py` replicates `pandora_ask` over HTTP
for a baseline, then adds the derived store as an auxiliary index:
an artefact match retrieves its **source chunk** (the expected
substring is checked in the original text, never in derived text).
Derived hits obey the service's own abstention discipline: ≥ 2
distinct query terms **and** ≥ 1 discriminative term (df ≤ 1023 in
`index.txt`). The live service is unchanged.

| | answerable | abstain-correct |
|---|---|---|
| baseline (live service) | 23/32 | 3/8 |
| with derived layer | **31/32** | **3/8** |

Flips: probes 17, 19, 24, 25, 26, 27, 30, 31 (Declaration, Paine,
Mill liberty, Beagle, Newton prism, Milton, Thoreau, Bacon) went
miss → hit. The one remaining miss, probe 18 (Constitution, "more
perfect Union"), is instructive: neither `constitution` nor `form`
is discriminative under the df rule, so the derived layer abstains
exactly as the service does. No abstention regressions: an earlier
harness version without the discriminative-term rule scored 2/8 on
abstention (spurious matches on "world war ii end" / "first personal
computer released"); with the rule it is back to 3/8, the baseline.

## Storage accounting (for Pandora Compress)

First run: 218 admitted artefacts covering 71 passage chunks
(61,558 raw source bytes) + 17 Webster entries. Derived store:
`artefacts.jsonl` ≈ 81 KB including provenance/state metadata;
artefact text alone ≈ 35 KB. The semantic layer is an *index into*
the lossless layer, not a copy of it: its size grows with the number
of enhanced chunks, not with corpus size, and the lossless originals
remain the storage of record. (Exact per-run numbers are in
`derived/MANIFEST.md`.)
