# Pandora DB — data layer (passage chunks + inverted index)

Built by `tools/pandora_build.cor` (MISSION — CORDON REFINEMENT 01,
child B). The builder turns the staged Library v2 prepared texts
(104 Project Gutenberg files, metadata + SHA-256 from
`docs/datasets/library-v2-manifest.md`) into the serving data under
`/srv/pandora-db/data/`. The Webster's 1913 atoms trio
(`atoms.txt` / `atoms.cap2` / `atoms.cidx`) is staged alongside and
referenced, not re-chunked: `sources.txt` carries it as source
`websters-1913` with chunk count 0, and the atom store's correctness
reference is `capidx check` against the trio (200 randomised
lookups, 0 mismatches at build time).

## Builder

```
cordon build runtime/tensor.cor runtime/lm.cor tools/pandora_build.cor -o build/pandora_build
build/pandora_build --staging /srv/pandora-db/staging \
    --manifest docs/datasets/library-v2-manifest.md \
    --outdir /srv/pandora-db/data --ts <iso8601-utc>
```

Two passes over the corpus. Pass 1 chunks every source and counts
per-term document frequency. Pass 2 re-chunks deterministically
(same ordinals), emits the chunk blob + metadata + source table,
builds postings only for terms with DF >= 2, and runs the advisory
content probes. Postings are stored per term as a linked list of
<=512-char text nodes in ordinal order, so emission is a sort of
the term keys plus a list walk.

## Exclusion gate (hard)

Before any output is written the builder hashes every input and
refuses (exit 3) if: any input SHA-256 equals the frozen
evalproto-1 heldout corpus (`1fbc3321…`, The Time Machine) or the
frozen audit corpus (`410064df…`, A Christmas Carol); any input
filename contains `time-machine` or `christmas-carol`; any input
path contains `datasets/eval`; any pg hash differs from the
manifest's SHA-256 column; or `atoms.txt` differs from the known
CAP v2 source hash (`ac218ccf…`). After building, the advisory
probe counts `Marley was dead` and `the Time Traveller` across all
chunk text; both counts are recorded in `BUILD.txt` (expected 0).

## Chunking

Split each source on blank lines into paragraphs; merge consecutive
paragraphs into chunks of at most ~900 chars (paragraphs joined with
`\n\n`); never split a paragraph unless it alone exceeds 1200
chars, in which case hard-split at a sentence (`. `) or space
boundary near 900 chars (a final piece under 40 chars is folded
into the previous piece); drop chunks under 40 chars. The global
chunk ordinal is 0-based, in order across all sources sorted by
source id (pg sources in ascending numeric PG id = manifest order).

## Output formats (in /srv/pandora-db/data/)

- `sources.txt` — first line is the atoms source
  (`SRC|websters-1913|Webster's Revised Unabridged Dictionary|reference|1913|Public domain|<bytes>|<sha256>|0`),
  then one line per pg source:
  `SRC|<id>|<title>|<domain>|<era>|Public domain (Project Gutenberg)|<bytes>|<sha256>|<chunkcount>`.
- `chunks.txt` — per chunk: header line
  `CHUNK|<ord>|<srcid>|<charoff_in_source>|<textlen>`, then exactly
  textlen bytes of chunk text, then a newline.
- `chunkmeta.txt` — per chunk:
  `C|<ord>|<srcid>|<charoff>|<bloboff>|<textlen>`, where bloboff is
  the byte offset of the chunk text inside `chunks.txt`.
- `index.txt` — one line per term, sorted by term:
  `TERM|<term>|<ord>:<freq>,<ord>:<freq>,...` with postings in
  ascending ordinal order. Terms are lowercase `[a-z0-9']` words of
  length >= 3; hapax terms (document frequency 1) are excluded. No
  stopword removal — the client does query-side stopwording.
- `BUILD.txt` — build record: timestamp, input-hash summary,
  exclusion-gate result, probe counts, totals (sources, chunks,
  terms, postings) and per-output sizes + SHA-256.
