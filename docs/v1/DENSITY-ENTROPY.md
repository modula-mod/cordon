# Density Engine 5 — ENTROPY (design, pre-registered)

Branch `density/entropy` · Clone `/root/cordon-density/entropy` · Base `55285ea`
Spec: DENSITY-ENGINES-PROGRAMME.md §4 · Gate **G-D1** · Claim type **(a) LOSSLESS only**

## Purpose

Lossless coding of quantised weight artefacts, in Cordon. Squeeze the true
stored bytes of any quantised artefact toward the zero-order entropy of its
symbol stream. Entropy is the last storage stage of the pipeline: it is
lossless *over its input* and launders nothing upstream. **This engine
preserves exactly what quantisation left — no more, no less.** It must never
be presented as improving a lossy artefact's capability.

## Prior art in-tree

- `runtime/c1000.cor` — a proven order-0 32-bit carryless range coder
  (`c1k_rc_encode`/`c1k_rc_decode`, TOT=16384 scaled frequencies) used by the
  `.c1000` research format on streams ≤ 65,535 bytes. This engine adopts the
  same arithmetic discipline (scaled static frequencies, min freq 1, table
  stored as (K−1) u16) and extends it to artefact-scale streams by chunking.
- `tools/entropy.cor` — measurement only (zero-order entropy headroom of
  CPAK1 payloads); not a coder. This engine is the coder that tool sized.

## Interface

```
entropy_encode(source_bytes, mode) -> ENT1 container bytes + manifest
entropy_decode(ENT1 container bytes) -> source_bytes   (bit-exact or fail)
```

CLI (`tools/density/entropy/entropy.cor`):

- `entropy encode --in <file> --out <file.ent1> [--mode byte|nibble|auto] [--chunk <symbols>]`
- `entropy decode --in <file.ent1> --out <file>`
- `entropy verify --in <source> --coded <file.ent1>` — decode, sha256 both, compare (Seal discipline: `sha256(read_file(path))`)
- `entropy measure --in <file> [--mode byte|nibble]` — zero-order entropy, implied floor bytes
- `entropy selftest` — known-answer vectors (below); exit non-zero on any failure

## Symbol modes

- `byte` — symbols are the source bytes (K=256).
- `nibble` — symbols are the nibbles of each byte, low nibble first
  (K=16); matches the semantic symbol order of the scale programme's
  packed int4/int2/int1 code streams. Chunk size forced even.
- `auto` — one histogram pass over both alphabets; the mode with the
  smaller estimated total (N·H/8 + per-chunk table/header overhead) is
  chosen and recorded in the container header.

## ENT1 container (every byte counted in stored bytes)

Header (91 B): magic `ENT1` (4) · mode u8 (1) · K u16 LE (2) ·
chunk_symbols u32 LE (4) · total_symbols u64 LE (8) · source_bytes
u64 LE (8) · source sha256 as 64 ASCII hex chars (64).

Per chunk: n_syms u32 LE (4) · scaled freq table (K−1) × u16 LE ·
coded_len u32 LE (4) · coded bytes. Frequencies scaled to TOT=16384,
every symbol freq ≥ 1, same scaling rule as the c1000 coder; the decoder
derives freq[K−1] = TOT − Σ stored. Decoder uses binary search over the
cumulative table (the c1000 decoder's linear scan does not scale to
artefact-size streams).

Default chunk = 1,048,576 symbols: local histograms track per-region
statistics of the weight stream; table cost is 510 B/chunk (byte mode)
or 30 B/chunk (nibble mode).

## Counting

Stored bytes = the whole ENT1 file. For composed artefacts (e.g. a scale
programme `.pkq` with its DEFLATE payload replaced by an ENT1-coded
payload): stored = pkq header + scales + ENT1 file, every component
counted. Density = unique params ÷ stored bytes. The running programme's
own figure (zlib DEFLATE inside `.pkq`) is reported on the same artefacts
for comparison.

## Known-answer vectors (selftest, run before any artefact)

1. empty stream · 2. single byte · 3. 1000 × one byte ·
4. repeated English sentence · 5. 100,000 LCG pseudo-random bytes
(round-trip; size ≈ raw + tables) · 6. skewed 3-symbol stream, 50,000
symbols (coded < 0.25 × raw) · 7. nibble mode on a peaked 16-symbol
stream · 8. stream of exactly chunk_symbols, and chunk_symbols + 1
(chunk-boundary handling). Every vector: decode(encode(x)) == x by
sha256, not sampling.

## Gate G-D1 (pre-registered)

Bit-exact round-trip (sha256 equality) on **every** test artefact:
the INT8 served artefact (`weights.bcq`, 20,616,001 B), each
quantisation-curve variant's packed code stream (composed with its pkq
header + scales), and any Dictionary output that exists at run time.
Densities reported per artefact with all metadata counted; encode/decode
run under `modula-agent-run` with wall time and peak RSS reported.

## Non-goals

No lossy step of any kind. No probability model trained on frozen
evaluation corpora (models derive from the artefact itself only). No
capability claim of any kind — this engine has none to make.
