# CTXT1 — compiled text for Cordon

Status: implemented and measured (2026-12-27). Tool: `tools/ctxt.cor`
(measurements: `tools/ctxtstats.cor`). Scratch provenance: built and
proven in `~/workspace/ctxt/` against the v1.8.4 tree; shipped to
this repo in push #3 (2026-12-27) on Andrei's order.

## Why

A `.txt` corpus costs 1 byte per character, carries no binding to
the tokeniser that will consume it, and must be re-encoded by every
training job. TOKP1 (tools/tokpack.cor) fixed the binding and the
re-encoding: the BPE token stream at a flat `ceil(log2(vocab))`
bits per id — 31,250,046 B for the 59,125,144 B library (1.892×).

CTXT is the next step: text that is *born compiled* — tokenised,
entropy-coded, blocked for random access, and hash-chained for
integrity, in one artifact a trainer can consume directly.

## The four layers

1. **TOKEN** — the corpus is BPE-encoded once. The header binds
   the artifact to the exact source (`corpus_sha`, sha256 of the
   text) and the exact tokeniser (`merges_sha`, the tokpack
   merges hash). A consumer with different merges is refused.
2. **ENTROPY** — the token stream is entropy-coded per block with
   a corpus-global zero-order model. Two coders:
   - `huff0`: canonical Huffman (code lengths from a two-queue
     Huffman construction, the `runtime/packed.cor` lineage). The
     table section stores one length byte per vocabulary symbol.
   - `range0`: a 32-bit range coder over the token frequencies
     scaled to a total of 2^15 (Witten–Neal–Cleary with underflow
     pending bits). The table section stores the exact scaled
     frequency of every symbol (u32le).
   Every table byte is inside the artifact and counted in its size.
3. **BLOCK / INDEX** — the stream is cut into blocks of
   `block_tokens` tokens (8192). Each block is coded independently
   (fresh coder state), so block *N* decodes without touching
   blocks 1..N−1. The index stores, per block: payload offset
   (u32le, payload-relative), payload length (u32le), token count
   (u32le), and a 32-byte chain hash — 44 bytes per block.
   The chain is the `.prov` discipline applied to text:
   `chain_i = sha256(chain_{i-1} ‖ payload_i)`, with
   `chain_{-1} = corpus_sha`. A single-block fetch verifies
   against `chain_{i-1}` from the index; a full unpack verifies
   the whole chain and the head hash in the header.
4. **STRUCTURE** — reserved, not in v1's stream. The header
   carries `dict_entries` / `dict_bytes` (0 in v1). The layer's
   job is a corpus-level phrase dictionary: spans that repeat
   across the corpus stored once and referenced by id. Its
   headroom is measured, not guessed — see "Headroom" below.

## Byte layout

```
[header]  one text line:
  CTXT1 vocab <v> bits <b> tokens <N> block_tokens <B> blocks <nb>
  coder <huff0|range0> corpus_sha <hex> merges_sha <hex>
  table_bytes <n> index_bytes <n> payload_bytes <n> total_bytes <n>
  dict_entries 0 dict_bytes 0 chain_head <hex> ENDHDR\n
[table]   huff0: <v> code-length bytes | range0: <v> × u32le scaled freqs
[index]   <nb> × (u32le offset, u32le length, u32le ntok, 32-byte chain)
[payload] the coded blocks, concatenated in order
```

All sizes in the header count real bytes, including the header
itself (`total_bytes` is the file size; it is computed by
iterating the header build until the digit count is stable).

## Measured — library-v2 sample (pg1228.txt, 945,450 B, Darwin)

Tokeniser: `tokref.cmodel` merges (512 merges, vocab 768, 10
bits/id flat). 405,755 tokens. Token-stream entropy H0 = 8.0808
bits, H1 (first-order conditional) = 4.9954 bits.

| artifact | bytes | ratio | bits/token |
|---|---|---|---|
| raw .txt | 945,450 | 1.000× | — |
| TOKP flat payload (10 bits/id) | 507,194 | 1.864× | 10.000 |
| CTXT huff0 total | 414,754 | 2.280× | 8.111 payload |
| CTXT range0 total | 415,689 | 2.274× | 8.084 payload |
| gzip -9 (external reference) | 309,440 | 3.056× | — |
| zstd -19 (external reference) | 248,577 | 3.804× | — |

Stated plainly: on this single book, both external compressors
beat CTXT1's ratio. They model byte-level context and repetition
across the whole file; CTXT1's entropy layer is a zero-order
token coder, and pays for block independence, an integrity
chain, and tokeniser binding. What they cannot do is be read as
a token stream, fetched by block, or verified per block. The
headroom section below measures exactly the two effects (context,
repetition) that close most of this gap in a v2 coder.

huff0 accounting: payload 411,372 + table 768 + index 2,200 +
header 414 = 414,754. range0: payload 410,001 + table 3,072 +
index 2,200 + header 416 = 415,689. At this size the Huffman
table is cheaper than the range model table; the range coder's
payload is smaller (it sits 0.003 bits/token above H0, vs
Huffman's 0.030) and wins as the corpus grows.

Roundtrip: `decode(encode(x))` sha256-identical for both coders
(`ROUNDTRIP: MATCH`, chain OK over 50 blocks). Cross-coder
consistency: block 3 decodes to the identical token ids under
both coders (same `ids_sha`).

Random access (200 seeded fetches, decode + chain-verify of one
8192-token block from the loaded image): huff0 p50 1 ms / p95
72 ms / mean 10.6 ms; range0 p50 18 ms / p95 95 ms / mean
36.8 ms — measured on a heavily shared VM (load ~30), so the
tails are contention, not format. For scale: CAP's atom lookups
benchmarked p50 4 ms / p95 5 ms on a quieter machine.

Trainability: the token stream read back from CTXT is
bit-identical to the text path's — the sha256 of the first
200,000 token ids from `ctxt stream` equals `ctxt textids`
(oracle `tok_encode`) exactly.

## Measured — the real library (59,125,144 B)

Tokeniser of record: the m3000 tokeniser (512 merges, vocab
768), merges_sha `0fda5a1b…`. 24,999,877 tokens. H0 = 8.3641
bits/token, H1 = 5.8904 bits/token. The pack consumed the
canonical TOKP1 stream directly (`pack --tokp`, hashes
verified) because re-encoding 59 MB peaks at ~2.5 GB of
transient arrays in the fast BPE encoder.

| artifact | bytes | ratio | bits/token |
|---|---|---|---|
| raw .txt | 59,125,144 | 1.000× | — |
| TOKP1 flat total | 31,250,046 | 1.892× | 10.000 |
| CTXT huff0 total | 26,364,389 | 2.243× | 8.393 payload |
| CTXT range0 total | 26,286,191 | 2.249× | 8.368 payload |
| gzip -9 (external reference) | 21,754,037 | 2.718× | — |
| zstd -19 (external reference) | 15,727,382 | 3.760× | — |

huff0 accounting: payload 26,228,909 + table 768 + index
134,288 (3,052 blocks × 44 B) + header 424 = 26,364,389.
range0: payload 26,148,405 + table 3,072 + index 134,288 +
header 426 = 26,286,191.

Roundtrip: **both coders byte-identical** (`ROUNDTRIP: MATCH`,
decoded sha = corpus sha `cb1c0c407e…`, chain OK over 3,052
blocks; decode+verify+expand 23.8 s huff0 / 45.4 s range0
in-process). Block 1000 returns identical token ids from both
artifacts; the last block's chain link equals the header's
chain head. Random access (200 fetches): huff0 p50 1 ms /
p95 4 ms / mean 2.5 ms; range0 p50 4 ms / p95 66 ms /
mean 10.9 ms. Trainability: the first 1,000,000 token ids
streamed from both artifacts hash identically to the TOKP1
stream's own first-1M hash (`9151896f…`).

Span headroom on the library (same method as the v2 sample;
modelled at H0 = 8.3641 bits/token): L8 — 1,683,665 distinct
repeated spans, 2,396,921 extra occurrences, 12,857,324 B
modelled saving (upper bound); L16 — 1,148,870 distinct,
1,176,289 extra, 16,148,331 B. The L32 row's modelled saving
(33.7 MB) exceeds the whole payload, which is the overlap
effect in plain sight: at long spans the overlapping-window
count dominates, and the honest centre of the estimate is
L8–L16 — on the order of 13–16 MB of the 26.1 MB payload is
repeated spans.

## Headroom (structure layer + context)

Two distinct, measured gaps remain above CTXT1's zero-order
coding, and they are not the same gap:

- **Context**: H1 = 4.9954 bits vs H0 = 8.0808 bits on the v2
  sample — a first-order context model could in principle cut
  the payload by a further ~38%. That is a coder upgrade
  (context-mixing arithmetic coding), not a format change:
  blocks stay independent if the model resets per block.
- **Repetition across the corpus**: repeated token spans,
  counted by dual-mod rolling hash over the token stream
  (overlapping occurrences included, so these are upper
  bounds), v2 sample, modelled at the achieved 8.11
  bits/token with a 24-bit reference per repeat occurrence:

  | span L | extra occurrences | repeat mass (upper) | modelled saving |
  |---|---|---|---|
  | 4 | 174,116 | 696,464 tok | 181,150 B |
  | 8 | 30,836 | 246,688 tok | 156,671 B |
  | 16 | 2,021 | 32,336 tok | 26,599 B |
  | 32 | 139 | 4,448 tok | 4,075 B |

  The L8 row is the honest centre of the estimate: ~157 KB of
  a 411 KB payload is repeated 8-token spans. A v2 dictionary
  layer is worth building; the L4 row overstates (short spans
  overlap heavily and a 24-bit reference barely beats 4 tokens
  of entropy coding).

## The Shannon note, plainly

A zero-order entropy coder approaches the token stream's
zero-order entropy H0 and cannot pass it: CTXT's payload *is*
the token stream at ~H0 bits per token (range0: H0 + 0.003).
Everything beyond that must come from modelling more of the
stream's structure — the conditional entropy H1 for context,
and the *joint* entropy across documents for repetition: the
library is not 59 MB of independent text, it is ~60 books
sharing one language, one era's boilerplate, and whole repeated
passages, and that shared structure is information the
zero-order coder prices as if it were new. The structure layer
exists to collect exactly that difference. CTXT does not beat
Shannon; it itemises where the stream's redundancy actually
lives and takes it layer by layer.

## Tooling

```
ctxt pack      --ckpt <ckpt> --in <corpus.txt> --out <file.ctxt> [--coder huff0|range0] [--block 8192]
ctxt unpack    --ckpt <ckpt> --in <file.ctxt> --out <corpus.txt>   (chain + sha verified)
ctxt info      --in <file.ctxt>
ctxt block     --in <file.ctxt> --index <i> [--ckpt <ckpt>]        (one block, chain-verified)
ctxt randbench --in <file.ctxt> --n 200 --seed 12345
ctxt blob      --ctxt <file.ctxt> --in <block.bin> --ntok <n>      (decode a dd-extracted block)
ctxt stream    --in <file.ctxt> --n 1000000                        (token-stream reader)
ctxt textids   --ckpt <ckpt> --in <corpus.txt> --n 1000000 [--fast]
ctxtstats      --ckpt <ckpt> --in <corpus.txt> [--bpt <bits>]      (H0/H1 + span headroom)
```

Two implementation notes worth keeping:

- The tools load **only the tokeniser** from a checkpoint
  (`cx_load_tok`): `lm_load_any` parses every weight and Adam
  value byte-by-byte, which costs minutes of CPU on a 21 MB
  checkpoint; CTXT needs the merges, which live in the BIN2
  header. The extracted `Tok` is identical.
- Text decode uses a chunked builder (`cx_decode_text`):
  runtime `tok_decode` appends byte-by-byte to one string,
  which is quadratic — measured 380 s wall for a 945 KB corpus
  under contention vs 2.2 s chunked, and simply infeasible at
  59 MB.
- Readers must slice, not pass the image around: helpers that
  take the whole file string by value copy it per call in
  generated C++ (~6 copies of 26 MB per block made a library
  unpack cost ~12 min of CPU). The shipped reader parses the
  index once with raw byte indexing and decodes each block
  from its own slice — full library decode+verify+expand is
  then 23.8 s (huff0) / 45.4 s (range0) in-process.
- One range-coder bug was found and fixed during the proofs:
  the termination flush emitted one bit too few, corrupting
  the last symbols of ~5 of 50 blocks (decoded text 5 bytes
  long). The fix follows Witten–Neal–Cleary exactly
  (pending++, then the distinguishing bit plus `pending`
  complements); after it, range0 roundtrips byte-identically
  and its per-block ids match huff0's block for block.
