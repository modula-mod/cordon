# Pandora Eclipse — RESEARCH

**Status: RESEARCH. Nothing in this document is a serving component, a
product claim, or a capability claim beyond the measurements printed
here. Eclipse serves nothing and is wired into no serving path.**

Eclipse is the Pandora family's research arm (concept:
`PANDORA-ECLIPSE-CONCEPT.md`, Andrei 2026-12-29). It asks the extreme
question of compression: *what is the smallest thing a file can be
reduced to, from which the original can be brought back to life — and
what, measurably, survives the revival?*

Two revivals live here and are **never conflated**:

- **Lossless eclipse** — the revived bytes are byte-identical to the
  original, proven by sha256. Compression in the strict sense.
- **Generative eclipse** — the stored form is a *seed*: a generator
  plus the smallest residue that cannot be regenerated. What returns
  may be equivalent without being identical. Fidelity is **scored**,
  and the scores travel with the artefact. A generative revival is
  UNVERIFIED until scored, and is never the original.

Doctrine: **compress redundancy, not intelligence; lossless ≠
generative.**

## What was built (v1, 2026-12-30)

`tools/eclipse/eclipse.py` — one research tool implementing both
revivals and the founding-experiment protocol (one paragraph → a
corpus of paragraphs → the library, each scale gated on the previous
scale's proof). Experiment-grade Python, like the PCAPX tooling it
stands beside; a Cordon port is owed only if Eclipse graduates from
research.

- **Lossless path:** per-unit zlib (level 9) with a shared 32 KiB
  corpus dictionary drawn from a training region disjoint from every
  sample, plus a sha256 manifest. Revival = decompress + hash check.
- **Generative path:** the generator is an order-2 word-level Markov
  chain in greedy argmax form (deterministic; ties break
  lexicographically), trained on 2,000,000 tokens from chunks with
  index ≥ 5000 — a region disjoint from all sampled paragraphs. The
  generator is stored reduced to exactly what revival consults
  (per context: argmax token, its count, context total): 492,581
  contexts, vocabulary 21,478, serialised **13,455,527 bytes**.
  The **seed** is the residue — tokens that cannot be regenerated:
  all content words, plus protected tokens (numbers, negations,
  mid-sentence capitals i.e. names, words outside the generator's
  vocabulary), in original order. Two tiers:
  - **G1** — residue as defined above.
  - **G2** — G1 minus tokens the generator predicts exactly, in
    original context, with probability ≥ 0.5 (protected tokens are
    never dropped). G2 tests whether "cannot be regenerated" can be
    pushed further; its recall is then a real measurement, not a
    construction.
  Revival is bridge generation: walk the residue in order, letting
  the generator fill between residue tokens with its argmax choices
  (≤ 6 fills per gap).

**Data:** the live Pandora serving corpus, `chunks.txt`
(92,056,530 bytes, sha256 `bbd71b98…`). Originals were hashed before
and after the run — **identical**; all work was done on copies.
`chunks.txt` stores hard-wrapped lines separated by blank lines, so
paragraphs were reconstructed at sentence boundaries (40–200 words);
9,464 paragraphs qualified in the sample region (chunks < 5000).
The corpus scale drew every 37th qualifying paragraph: 100
paragraphs spanning pg1, pg5, pg18, pg19, pg21, pg26, pg147.

## Scale 1 — the founding experiment (one paragraph)

The paragraph: pg1, chunk 0, 360 bytes, sha256 `95a13df8…` — the
Project Gutenberg front-matter paragraph of the Declaration of
Independence file (chosen deterministically: first qualifying
paragraph in the sample region).

| Path | Eclipsed size | Fidelity | Revival cost |
|---|---:|---|---:|
| Lossless | 231 B (**0.6417×**) | **byte-exact**, sha256 match | 0.031 ms |
| Generative G1 seed (raw) | 273 B (0.758×) | scored below | 0.114 ms class |
| Generative G1 seed (packed) | 196 B (**0.5444×**) | scored below | — |

Generative fidelity, this paragraph (G2 identical — no drops):
content recall **1.000** (by construction at G1: every content token
is in the seed), function-word recovery **0.296**, token F1
**0.616**, token sequence ratio **0.530**, revived length **1.43×**
the original, byte-exact **no**. The revival, verbatim, so the drift
is visible rather than summarised:

> "If you will be a good United States, and the most part,
> Declaration Independence E - text released Project Gutenberg,
> early and late, and the most 1971. title stored emailed
> instruction set required tape diskpack hand mounted retrieval.
> I am not sure that I disk pack size large cake. And the King,
> and cake. And the King, and carrier, and the most part, I cost
> $ 1500, contained the choicest sweetmeats and fruits. 5.] The
> first of these megabytes, file took 1 - 238) convince me that
> I 2%."

Every fact-bearing token of the original is present, in order. The
wording is not the original's: the greedy generator rambles,
invents connective tissue ("the choicest sweetmeats and fruits"
appears in no original), and loops. **This is a content-preserving,
wording-drifting reconstruction — measured, and labelled as such.**

## Scale 2 — a corpus of 100 paragraphs

Means across the 100 paragraphs (medians track means closely;
full per-paragraph rows in `tools/eclipse/founding-results.json`):

| Path | Size ratio | Fidelity | Revival cost |
|---|---:|---|---:|
| Lossless (shared dict) | **0.5515×** | **byte-exact, 100/100** | 0.040 ms |
| — reference: zlib, no dict | 0.6371× | byte-exact | — |
| — reference: lzma per-paragraph | 0.9046× | byte-exact | — |
| Generative G1, seed raw | 0.6889× | below | 0.114 ms |
| Generative G1, seed packed | **0.4422×** | below | — |
| Generative G2, seed packed | 0.4401× | below | 0.096 ms |

Generative fidelity (means): content recall **1.000** at G1
(construction), **0.9978** at G2 (min 0.96 — real, measured content
loss where drops were made); function-word recovery **0.398**;
token F1 **0.576** (G1) / 0.582 (G2); token sequence ratio **0.456**;
revived length **1.53×** the original; **byte-exact: 0 of 100**.
G2 dropped tokens in only 36 of 100 paragraphs, and 87.5% of dropped
tokens reappeared somewhere in their revival — but the extra size
saving over G1 is negligible (0.4422 → 0.4401) while the content
recall cost is real (1.000 → 0.9978). **G2, as specified, is not
worth its risk.**

## Scale 3 — the library (lossless path only)

The full `chunks.txt`, packed in 256 KiB blocks through the Eclipse
lossless path: 92,056,530 → **34,383,609 bytes (0.3735×)**, 352
blocks, **every block hash matches, whole file byte-identical**
(sha256 `bbd71b98…` on both sides). Eclipse 7.64 s, revive 0.63 s.
(Payload bytes only; the block manifest adds ~35 KB.) PCAPX measured
the same file at 0.3773 payload — Eclipse's independent lossless
path is in the same class, as expected: this layer is Compress's
ground, and Eclipse's floor. **Generative revival at library scale
was NOT run and is NOT claimed** — it is the gated next stage.

## The honest arithmetic of the generative path

- An **unpacked** generative seed (0.6889×) is *larger* than simply
  losslessly packing the whole paragraph (0.5515×). At paragraph
  scale, generative eclipse with a raw seed loses to ordinary
  compression outright.
- A **packed** seed (0.4422×) beats lossless whole-text packing by
  ≈ 0.109 of original size — ≈ 40 bytes per average paragraph here.
  The saving is real but it is bought by *not storing function
  words at all*; the generator then recovers only ~40% of them and
  pads the rest with drift (revivals run 1.53× long).
- The generator itself is 13,455,527 bytes. At the measured
  per-paragraph saving, it amortises only after roughly
  **330,000 paragraphs**. Below that scale, total footprint favours
  lossless, full stop. Generative eclipse is a library-scale idea
  or it is nothing — which is what the concept's ladder says.

## Verdict on the concept's core claim

"Generator + smallest residue revives the paragraph" — **measured
verdict: the facts survive; the paragraph does not.** With this
generator (greedy order-2 Markov — deliberately the smallest
generator that is honestly a generator), revival preserves the
content tokens and their order and the protected facts (numbers,
names, negations), at a packed size below lossless. It does not
preserve wording, length, or voice, and it invents connective text.
That is a research result, not a failure of the experiment: Eclipse
now has a floor (lossless, hash-proven at three scales), a first
generative measurement with scores attached, and a precise account
of where the generative path stands.

## The next stage, and what it must earn

Per the concept's ladder, generative eclipse at library scale is
gated on a generator that earns it. On this same frozen protocol
(same paragraph pools, same scores), a next-stage generator must
show, before any library-scale generative run is attempted:

- function-word recovery far above 0.398 (target ≥ 0.8),
- revived length ratio ≈ 1.0 (no filler loops; 1.53× is disqualifying),
- token F1 far above 0.58, with content recall held at 1.000 at G1.

Candidate generators, in the family's own order of preference: a
higher-order / better-smoothed statistical generator (cheap, still
ours), and — the real candidate — **the Cordon neural core itself
as the generator**, with the residue as its prompt-side constraint:
that is where Eclipse meets the Weight Engine's born-compressed
line and the CORDON-ESSENCE research. Seed minimisation (a G2 whose
drops are worth their risk) reopens only after the generator earns
it. Until then, Eclipse's lossless path stands as measured, and its
generative path stands as scored — UNVERIFIED for any use beyond
research, by design.

*Artefacts: `tools/eclipse/eclipse.py` (the tool),
`tools/eclipse/founding-results.json` (every measured row).
Working copies and run logs: `/root/cordon-eclipse/` on the VPS.
Originals untouched: sha256 of `/srv/pandora-db/data/*.txt`
identical before and after.*
