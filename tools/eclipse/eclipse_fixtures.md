# Eclipse — Cordon port: differential fixtures and evidence

`tools/eclipse/eclipse.cor` is the Cordon port of the former
`tools/eclipse/eclipse.py` (Pandora Eclipse research driver,
`docs/v1/PANDORA-ECLIPSE.md`). This file records the differential
proof the port was held to before the Python original was removed,
per `docs/v1/LANGUAGE-PROGRAMME.md`: same step, fixtures first,
divergences stated — never silent.

## Fixture

- Input: a byte-identical copy of the serving chunk corpus
  (`/srv/pandora-db/data/chunks.txt`, 92,056,530 bytes; the original
  was never touched — the copy lived in scratch space during the
  proof and both runs read the same copy).
- Oracle: the Python original, run fresh on the copy. Its output
  first had to reproduce the committed founding oracle
  (`tools/eclipse/founding-results.json`) — it did, on **every**
  deterministic field (the only difference was `chunks_path`, the
  command-line argument itself). The founding numbers are therefore
  the live differential target, not a stale record.
- Port run: `./build/cordon build runtime/json.cor tools/pyfmt.cor
  tools/pyjson.cor tools/eclipse/eclipse.cor`, then the binary on
  the same copy with the same arguments.

## Result

- **Deep comparison** (every key, in order, recursively) of the
  port's `results.json` against the oracle's: **0 differences**,
  after masking only the declared fields below.
- **Textual comparison**: both `results.json` and the full stdout
  are **byte-identical** after masking only the declared fields.

## Reproduced founding outcomes (identical in both implementations)

- Shared dictionary: 32,768 bytes, sha256 `33f95e8615224a79…`.
- Generator: 2,000,000 training tokens; 492,581 contexts;
  vocab 21,478.
- Pool: 9,464 qualifying paragraphs; corpus 100 paragraphs from
  7 books.
- Scale 1 (founding paragraph, 360 bytes, sha256 `95a13df8b24c…`):
  lossless 231 bytes (0.6417×), byte-exact; reference ratios
  zlib-nodict 0.6778, lzma 0.9333. G1 and G2 seeds both 273 bytes
  (0.7583×), packed 196 bytes (0.5444×); content recall 1.0,
  function-word recovery 0.2963, token F1 0.6162, token seq ratio
  0.5297, length ratio 1.4342; dropped tokens 0 (G1 == G2 here).
- Scale 2 (100 paragraphs): lossless mean ratio 0.5515,
  byte-exact all; G1 packed-seed ratio 0.4422, content recall 1.0,
  function recovery 0.3977, token F1 0.5756, seq ratio 0.4555,
  length ratio 1.5318; G2 packed 0.4401, content recall 0.9978,
  function recovery 0.3913, token F1 0.582, seq ratio 0.4577.
- Scale 3 (library, lossless): 92,056,530 → 34,383,609 bytes
  (0.3735×), 352 blocks, all block hashes match, whole file
  byte-identical after revival.

## Declared bounded substitutions (the only masked fields)

1. **`generator.serialised_bytes`** — the original reports
   `len(pickle.dumps(table, protocol=4))`, a CPython object-graph
   artefact, not a property of the table. The port reports its own
   canonical serialisation (ECLIPSE-NATIVE SERIALISATION v1:
   contexts sorted by (prev2, prev1); one line per context
   `prev2 \x01 prev1 \x01 best \x01 best_count \x01 total \n`,
   raw UTF-8): **10,423,225** bytes vs the pickle figure
   13,455,527. The two amortised-generator ratio fields that consume
   this number (`seed_plus_amortised_generator_ratio` and its
   scale-2 mean) are masked with it; every other ratio, seed size,
   recall and score is reproduced exactly.
2. **Timing fields** (`eclipse_ms`, `revive_ms`, `eclipse_s`,
   `revive_s`, and their aggregates) — runtime measurements,
   masked in both comparisons.

## Runtime support the port required

- New builtins `zlib_compress_dict` / `zlib_decompress_dict`
  (dictionary streams CPython's `zlib` produces: `deflateInit2`
  level 9, wbits 15, memLevel 9, strategy 0, `deflateSetDictionary`;
  the pre-existing `zlib_compress` wraps `compress2`, which cannot
  take a dictionary) and `lzma_compress` (`lzma_easy_encoder`,
  CRC64 — CPython `lzma.compress(preset=9)` defaults). Proven
  byte-identical to CPython on recorded vectors:
  `tests/eclipse_runtime_proofs.cor` (`ECLIPSE_RUNTIME_PROOFS
  PASS`), wired into `tests/run_tests.sh`.
- CPython semantics reproduced in Cordon where the original leans
  on them: `str.splitlines` (full Unicode line-boundary set),
  sentence/paragraph reconstruction regexes as hand scanners,
  Unicode `isalpha`/`isspace`/`isdigit`/`lower` over the ranges
  present in the corpus class tables, `re` tokeniser as a scanner,
  `difflib.SequenceMatcher.ratio` including autojunk — with the
  subtlety that CPython's match-extension loops key on `bjunk`
  (the `isjunk` set, empty here), **not** on the popular set; the
  first differential caught exactly this (token_seq_ratio low on
  22 of 200 rows until the extension loops were ported faithfully).
- JSON emission goes through `tools/pyjson.cor` (indent=1) and
  CPython float formatting through `tools/pyfmt.cor`, so
  `results.json` matches the original byte-for-byte modulo the
  masked fields above.

## Scope bound (stated in the port header)

The Unicode class tables cover the general ranges plus every
range actually present in the fixture corpus (verified: the corpus
is valid UTF-8 with no CR, NUL, SOH or NBSP bytes). Text far
outside those ranges could classify differently from CPython in
principle; on the founding corpus the classification is exact, as
the identical pool (9,464) and every downstream number show.
