# Cordon Battery Compressor (CBC)

Design by Andrei (2026-12-26). Central rule: **compress redundancy, not
intelligence.** The battery compresses *teaching cost* — it is a dataset
technology, upstream of any weight compression (ESSENCE-20T).

## The five stages

1. **Charge** — absorb books, documents, code and verified knowledge.
   Every source is recorded with provenance: origin, licence, publication
   date (era), integrity hash. Unverifiable or unlicensed material does
   not enter.
2. **Separate** — analyse the charged corpus: repetition, language
   patterns, facts, skills, relationships. Rare information is flagged
   for preservation, never blindly removed.
3. **Condense** — represent recurring structures compactly: shared
   dictionaries, reusable templates, knowledge relationships in Nodus,
   generator programs that produce varied examples on demand (the
   arithmetic curriculum is the first generator: rules + a compact
   generator instead of thousands of stored exercises), and
   value-selected passages for material that must be preserved verbatim
   (creative writing, unique knowledge).
4. **Discharge** — stream small batches of meaningful, varied training
   data into the training engine without expanding the whole battery
   into RAM. Domain batteries are mixed **by useful training examples,
   not by file size** — a 29 MB dictionary must not drown the reasoning
   curriculum.
5. **Recharge** — incorporate newly verified knowledge, then re-measure:
   previously learned capabilities are re-checked for deterioration
   before the recharged battery is accepted.

## The Reserve Cell (Andrei, 2026-12-26)

A second component inside CBC, with a **protected portion of the byte
budget** the main selector may not spend. It protects verified rare
definitions, names, facts, unusual language and minority concepts —
what density-based compression discards first.

Rarity alone does not earn protection: typos and scanning errors are
also rare. A rare item is **verified** when it is attested in a
reference vocabulary (Webster's 1913, the Moby word lists): a real word
the corpus happens to use seldom. Names (capitalised, mid-sentence)
and factual lines (quantities, dates) are reserve signals too.

Coverage is measured by **concepts, not unique words**: verified-rare
coverage, name coverage and factual-line retention are reported in
every battery manifest, alongside keyed vocabulary coverage.

First measurement (59.1 MB library, 90% target, reserve = 20% of the
budget, `tools/battery.cor` condense v2): the corpus holds **27,679
verified-rare concepts** — the long tail density compression throws
away. The reserve battery (5,913,090 B; 1,182,556 B of it protected
reserve) retained 33% of verified-rare concepts, 46% of names, 36% of
factual lines, 37% keyed vocabulary. Better than the unprotected
battery, not yet preservation: reserve selection still works at
20-line passage granularity, while definitions are line-sized.
Reserve v2 therefore selects at line granularity for definitional
material. The 98% target is an experiment in preserving knowledge
density, not in deleting 98% of the text.

## Knowledge Atoms (Andrei, 2026-12-26)

Below line granularity: each definition or factual relationship is a
compact record — concept, meaning, qualifiers (part of speech, era,
source), source reference — and Discharge renders atoms into complete
natural-language examples when training needs them, instead of
storing the examples.

Terms are not concepts. One term can carry several meanings
(polysemy); several terms can name one concept (synonymy). Atoms are
keyed by meaning, not by word: synonym lists link the terms that
share a concept, so the knowledge is stored once and named many ways.

Meanings are stored **verbatim**: dates, units and negation are part
of the meaning and are never stripped or rewritten; qualifiers are
additive metadata.

First extraction (`tools/atoms.cor`, Webster's 1913): **104,621 terms
→ 102,751 atoms** from the 29 MB dictionary. Discharge samples
include "Q: What is an aard-vark? A: An edentate mammal…" and the Aam
atom keeping its city-by-city gallon measures intact. Worked example
of the term/concept split: *abandon* yields two atoms (verb and
noun), each with its own synonym cluster.

**Synonyms are linked, never merged** (Andrei, 2026-12-26). "Yield"
and "surrender" overlap; they are not interchangeable in every
context. Synonymy is therefore a first-class LINK record between
atoms (`rel=synonym, note=overlap-not-identity`), and Discharge only
ever renders an atom's own meaning — a link is never used to
substitute one term's meaning for another's. Of 19,867 links
extracted, 11,439 resolve to a specific atom; the rest point to a
term (multiword phrases, or terms with no atom of their own).

**Every atom has a stable identity and a source location**: the id
embeds source, source line and term (`w1913:972045:zephyr`), the
record carries the line explicitly, and the store header records the
source file's SHA-256. Historical, conflicting and updated
definitions are therefore distinguishable records, never silent
overwrites.

**No hidden bytes** (Andrei, 2026-12-26): identity and link records
cost real bytes and are counted. The fully identified, linked atom
store is **19.0 MB** (the unidentified v2 store was 13.4 MB — the
difference is the price of identity, paid openly). Any CBC size
report must state battery bytes + atom store bytes + generator and
index bytes as one total, or explicitly declare a store as external
Nodus storage with its size stated. Nothing ships off the books.

Honest limits: atoms are split at Defn-block granularity (senses
inside a block are not yet separate atoms; sense counts are lower
bounds), and a Defn block can absorb following compound sub-entries
(observed on *zephyr*) — both are recorded parser-v2 work.

## Cordon Atom Pack (CAP) — lossless binary packing (Andrei, 2026-12-26)

The identity-and-links layer is mostly structure, so it packs
structurally — and, unlike semantic compression, **losslessly**:
decode(pack(x)) must equal x byte for byte, proven by `cap verify`
on the actual store (`tools/cap.cor`). Repeated strings (concepts,
parts of speech, meaning words) are interned in a shared dictionary
and referenced by compact numeric ids; source-line offsets are
delta-encoded; links reference atoms by ordinal; the readable
identity is reconstructed from fields; a sense index and the source
hash travel in the pack.

Measured on the Webster's store: **18,980,337 → 14,345,365 bytes
(−24.4%), LOSSLESS: PASS, decoded SHA-256 identical.** The pack
counts in full in every CBC size report (no hidden bytes).

**CAP v2** (`tools/cap2.cor`) adds entropy coding and block
independence. Each block of 512 atoms encodes its meaning-token
stream with a canonical Huffman code built from the block's own
symbol frequencies (dictionary refs, LITERAL, COPY) — the Huffman
stream is the bit-packed layer — and an LZ pass over the token
stream turns repeated definitional phrases into COPY operations.
Blocks are independently decompressible: a directory in the header
region locates every block, and `cap2 get --concept <term>` decodes
only the block(s) holding that concept. Measured: **9,480,573 bytes
(−50.1% vs the text store, −34% vs CAP v1), LOSSLESS: PASS**;
retrieving *zephyr* decoded **27,207 payload bytes of 9,480,573
(0.29%)**. Two bugs were caught by the byte-exactness gate during
development: a COPY source index that drifted as the history grew,
and a COPY spanning an atom boundary desynchronising the stream —
the decoder now expands each block's token stream whole and slices
it into atoms by count.

**Acceptance (2026-12-26): CAP v2 is FROZEN as the CBC baseline.**
Final check, measured with `cap2 bench` over 200 random concept
lookups through the real get path: **latency p50 4 ms, p95 5 ms,
max 24 ms**; **peak RSS 61,576 kB total** (22,324 kB at load —
runtime, pack, dictionary, directory — plus a 39,252 kB lookup
working set: the decoder materialises one block's token history
and texts at a time). Bytes decoded are not RAM; these are the
RAM numbers, and they sit at ~6% of the 1 GB runtime ceiling.

## Standing rules (Andrei, 2026-12-26)

- **Licence allowlist:** public domain, CC0, CC-BY. **CC BY-SA is
  outside the allowlist until Andrei explicitly approves it.** Simple
  English Wikipedia is therefore **quarantined**: it is not part of the
  training corpus and is not trained on. (Tatoeba's CC0 subset is in.)
- **Era labelling:** historical facts — particularly medicine, law and
  science — carry their publication dates. A 1911 encyclopaedia is
  historical knowledge, not modern authority. Dataset cards and battery
  manifests record the era of every source.
- **Per-domain batteries:** library v2 is organised by knowledge domain
  (fiction, reasoning, dialogue, science, history, medicine, law,
  reference, simple prose, letters, poetry, computing, generated
  curriculum), each with its own battery, mixed at discharge by example
  quota.
- **Size accounting is honest:** generators, dictionaries and indexes
  count toward the battery's size.

## First serious workload: library v2

Library v2 (target ~200 MB, built from the 20-scout survey of
2026-12-26, all sources licence-verified) is the CBC's first serious
workload. Headline research target:

- **200 MB library → 98% reduction → ~4 MB knowledge battery**,
  compared against the uncompressed library under the protocol below.
  (90% and 95% batteries are measured on the way.)

## Experiment protocol (Andrei, 2026-12-26)

Arms, all with identical starting weights (same declaration, same seed)
and matched training compute (same steps × batch × sequence):

- **A — full library** (uncompressed control)
- **B — ordinary subset** (random selection at the battery's byte size)
- **C — battery** (CBC-condensed at the same byte size)

Measured, per arm: frozen-eval loss (evalproto-1), unseen skills
(genqual battery), factual retention (a documented retention probe
derived from the training corpus — retention is the claim, so overlap
is the point), generation quality (genqual surface statistics), and
training speed. Targets are targets, not guaranteed results; whatever
the numbers say is what gets reported.

**Protocol corrections (Andrei, 2026-12-26 20:13), applied before
the run:** (1) **One tokenizer frozen across all arms** — BPE learned
once from the full library and loaded into every arm via the new
`cordon train --merges-from <ckpt>` flag (both drivers; merge-count
mismatch fails loudly); the first launch, in which arm B and C would
have learned their own tokenizers, was stopped and restarted under
the corrected protocol. (2) **Corpus membership is measured, never assumed**
(`probe exposure`): the full-library arm's corpus contains the
"dropped" probe lines too — kept-probe membership A 200/200,
B 17/200, C 200/200; dropped-probe membership A 200/200, B 15/200,
C 0/200. Scores are interpreted against this table, not against an
assumed zero. Membership is not confirmed training exposure
(Andrei, 2026-12-26 20:19): 400 steps × batch 16 × seq 64 sample
only a subset of corpus windows, so a member line may never have
been encountered in training. The table is labelled corpus
membership wherever it is reported.
(3) **Paraphrase pairs** (`probe paraphrase`): 100 kept-origin and
100 dropped-origin items in a template that appears in no corpus —
the same context with the number blanked, answered with the true
number vs the same item with one digit changed. An arm that knows
the fact scores the true file lower; an arm that only memorised
book wording gains nothing from wording it never saw. Known limit:
numbers weakly determined by context add equal noise to all arms.

Research foundations (references only): dataset distillation
(arXiv 2404.00264), training-data diversification (arXiv 2308.12284).
The implementation is entirely Cordon (`tools/battery.cor`), per the
Cordon-Only Doctrine.

## The Cordon Compression Ratchet (Andrei, 2026-12-26 20:20–20:24)

CBC need not run once. A battery can itself be condensed — round 2
keeps 10% of the round-1 battery (99% total reduction) — and
batteries can specialise: one per knowledge domain (the standing
per-domain rule), discharged in mixture by example quota, or a
small always-resident core battery plus larger domain batteries
loaded on demand (the ESSENCE-20T chunk pattern, applied to data).

**The Cordon Compression Ratchet: every generation gets smaller
only when it passes the previous generation's capability tests.**
Three disciplines keep it honest:

- **Every round re-proves retention.** Compression composes
  multiplicatively on bytes but not on value; each round is judged
  by the same frozen eval, retention probes and paraphrase pairs,
  against the previous generation's scores. A round that fails its
  proof stops the ratchet.
- **Benchmarks, not floors.** CAP's 9.5 MB is the best *measured*
  result so far for the atom store — a benchmark to beat, not a
  proven theoretical floor. No compression figure in this programme
  is treated as a limit until a proof says so.
- **Data compression composes with weight compression.** CBC
  shrinks what training costs; distillation shrinks the trained
  model. A battery-trained model can still be halved by the
  essence loop — the two ratchets multiply.

**Ratchet-proof evaluation (2026-12-26, external audit + Andrei's
priorities).** The ratchet rule holds only if its instruments
cannot fail open:
- `cordon distil` exits non-zero when the essence proof FAILs
  (previously it printed FAIL and exited 0); the suite asserts
  `ESSENCE PROOF: PASS`, not just the header.
- `cordon gate` is **pinned to evalproto-1 by default**: data
  whose SHA-256 is not a frozen protocol corpus is refused.
  Research scoring (retention probes, paraphrase pairs) requires
  the explicit `--research` flag and is labelled `protocol
  research` in the gate record — it can never masquerade as a
  protocol measurement.
- The gate scores over **32 windows by default** (`--windows`),
  recorded in the `.gate` file, so a lucky 8-window slice cannot
  skew a ratchet round. evalproto-1 itself stays at 8 windows —
  frozen means frozen; a future evalproto-2 may re-baseline.
- Train/eval isolation is canonicalised: trailing-whitespace
  variants are hashed stripped, and a CR-insensitive KMP scan
  refuses any corpus containing a genuine eval text (CRLF copies,
  embedded copies, padded copies). Previously one appended newline
  bypassed the exact-hash check.
- **Per-domain probes (designed, lands with library v2):** probe
  sets are built per knowledge domain and gated per domain, so
  compressing or mixing one domain cannot silently degrade
  another; the ratchet compares per-domain retention, not only
  the global mean.

**Round D design (prepared, gated on the first experiment's
table):** three arms at 590 KB, same declaration, same frozen
tokenizer, same probes —
**D-rec**: the round-1 battery condensed again to 10% of itself;
**D-direct**: a 590 KB battery condensed *directly from the
original 59.1 MB library* in a single pass (Andrei's control: it
isolates whether recursion itself adds value over selecting the
same budget in one pass);
**D-rand**: a random 590 KB of the library (the standing baseline).
D-rec beating D-direct is the recursion claim; D-direct beating
D-rec would kill it, and either result is reported as measured.
