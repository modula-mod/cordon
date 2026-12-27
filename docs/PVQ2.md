# Pandora Scale — PVQ2: entropy-coded dictionary indices, block by block

Tree: `~/workspace/pandora-blk/` (scratch copied from `~/workspace/pandora-vqrt/`,
toolchain rebuilt here; fixpoint OK; nothing pushed). The PVQ1 report is
preserved as `REPORT-PVQ1.md`.
Base model: the medium checkpoint `m3000.cmodel` (996,864 params, f64 heldout
4.736843261253657 under evalproto-1). Cells: B4/K4096 and B8/K256, same
vqpack2 recipe as the PVQ work (deterministic k-means, 25 Lloyd rounds, int8
codebook variant).

**Identity of record (Andrei's distinction, kept throughout): PVQ execution is
identical to its quantised reconstruction, NOT to the f64 model.** Every
"delta 0.0" below is PVQ2 vs PVQ1 execution of the *same* quantised weights.
The deviations of the quantised reconstructions themselves from the f64 model
are +0.108 (B4/K4096) and +0.674 (B8/K256) heldout, as established in the PVQ
report.

## Verdict in one paragraph

PVQ2 works and passes every correctness gate: heldout and greedy generation
are bit-identical to PVQ1, load decodes **0 index bytes**, and the decoded
working set is bounded by a constant (≤ 8 blocks, ≤ 512 KiB) at any model
size. On price: at 1M params block-wise Huffman does **not** pay in bytes —
PVQ2 is +0.50% (B4) / +0.71% (B8) *larger* than PVQ1, because the large
tensors' index streams are near-maximal entropy (57 of 66 B4 blocks fail the
shrink test; only small near-constant tensors compress). The win is not size,
it is the residency/startup shape: the decoded set stays ≤ 512 KiB while a
decode-everything design pays O(N) time and memory at load. The cost is
speed: the bounded cache re-decodes blocks on every forward pass, making
PVQ2 generation roughly 2× the CPU of PVQ1 (≈5–10× in wall terms on this
heavily contended VM).

## 1. Design

### PVQ1 (recap, from pandora-vqrt)

Header (model config, tokeniser, per-tensor records), int8-quantised codebook,
then ONE flat bit-packed index payload (idxbits = ceil(log2 K) per index).
The runtime gathers codebook vectors straight out of the packed stream; it
never materialises a dense weight tensor. PVQ1 files: B4/K4096 398,805 B
(header 8,597 + codebook 16,384 + index 373,824); B8/K256 135,249 B
(8,593 + 2,048 + 124,608).

### PVQ2 (this work)

Format id `PVQ2`. Each tensor's flat index range is partitioned into
independent blocks of **IB = 8192 indices** (rationale below). Per block the
writer builds a canonical Huffman code over the block's own index histogram
(cap2/`runtime/packed.cor` conventions: length-limited, canonical,
lengths-only table, shrink-or-plain per block) and stores whichever is
smaller: the Huffman stream (flag `coded=1`, table embedded at the head of
the block's stored bytes) or the plain bit-packed stream (flag `coded=0`).
The header gains:

- a `config` field `ibsize`;
- per tensor, a 6th field `ib0` = the tensor's first block number;
- one `iblock <off> <len> <coded> <count> <blk0>` directory line per block
  (offset/length relative to the start of the index payload; `blk0` = the
  block's first flat index).

The writer refuses loudly if a tensor's block count is not aligned with its
index range (a programming-error guard, not a data condition). Codebook
unchanged (resident; 16,384 B at B4/K4096, 2,048 B at B8/K256).

Runtime (`runtime/packedvq.cor`, PVQ2 section): the loader reads the header
and directory and **decodes nothing**. On first touch of an index, the
owning block is decoded into a bounded LRU cache of **at most 8 decoded
blocks** (a decoded block is at most 8192 f64 = 64 KiB, so the decoded
working set is ≤ 512 KiB by construction, independent of model size).
Eviction is LRU across all tensors. Instrumentation (`pvq2_stat_*` counters)
reports decode events, distinct blocks touched, total bytes decoded, and
the high-water resident decoded bytes. PVQ1 files still load through the
original path unchanged (ibsize = 0).

Block size rationale: IB = 8192 indices = 12,288 B of plain payload at
idxbits 12 (8,192 B at idxbits 8). It is large enough that a per-block table
(~15–130 B for the distributions that occur) is ≤ ~1% of a block when coding
wins, small enough that 8 resident blocks (≤ 512 KiB decoded) stay in the
same RAM class as PVQ1's ~6 MB process, and coarse enough that the directory
stays tiny (66 blocks for the whole 1M-param model). Sensitivity to this
choice is measured in §4 — it turns out not to matter for bytes, because
almost no large block codes at either size.

Tools: `tools/vqpack3.cor` (PVQ1 → PVQ2 converter; verifies **every** index
of the written file by decoding each block through the runtime path —
249,216 / 124,608 indices checked, 0 mismatches — plus a stride-613 spot
check through the bounded cache), `tools/pvqrun2.cor` (instrumented CLI:
`--info` reports decoded-at-load; `--eval` / `--gen` report decode counters
and VmHWM). All sources are in this tree; `runtime/packedvq.cor` is the only
runtime file changed, plus header fields in the `PQT` struct.

## 2. Medium-model gates (both cells)

### Correctness — PASS, delta exactly 0.0

| cell | PVQ1 heldout | PVQ2 heldout | greedy 32-token generation |
|---|---|---|---|
| B4/K4096 | 4.845039821918957 | 4.845039821918957 | byte-identical, both runs |
| B8/K256 | 5.410782084880735 | 5.410782084880735 | byte-identical, both runs |

Generated texts (prompt "Alice was", greedy): B4 —
`ond\n\nsed the cccccccccccccction, as she was sed inction, as ` ;
B8 — `ning. _\n\nsinto alled de still\n\nstill_Scofft corn\n\nstill`.
Identical strings from PVQ1 and PVQ2 in every run. (These are the quantised
reconstructions' outputs — see the identity note at the top.)

### Stored bytes — PVQ2 does not pay at 1M params

| cell | PVQ1 total | PVQ2 total | Δ | header | index payload | tables inside payload | blocks | blocks coded |
|---|---|---|---|---|---|---|---|---|
| B4/K4096 | 398,805 | 400,783 | **+1,978 (+0.50%)** | 8,597 → 10,813 (+2,216) | 373,824 → 373,586 (−238) | 126 | 66 | 9 |
| B8/K256 | 135,249 | 136,205 | **+956 (+0.71%)** | 8,593 → 10,382 (+1,789) | 124,608 → 123,775 (−833) | 2,866 | 56 | 18 |

Itemised: the entropy saving on the payload (−238 B / −833 B) does not cover
the block directory and extra header fields (+2,216 B / +1,789 B). Why so
little saving: **the blocks that code are only the small, near-constant
tensors** (norm gains, biases — a handful of distinct indices per block,
tables ~14 B each). The large weight matrices' block index distributions
are near-uniform over K, so their entropy is ≈ idxbits and the shrink test
correctly keeps them plain: 57/66 blocks plain at B4, 38/56 at B8. This is a
measurement about *this* quantiser's index statistics, not about Huffman:
with near-uniform usage there is nothing for entropy coding to win, per
block or globally (the earlier per-tensor Huffman result on CPAK int4
worked because int4 *values* are heavily centre-weighted; VQ *indices* of a
well-used codebook are not).

### Startup — decoded at load: 0, both formats, by instrumentation

| cell | format | index bytes decoded at load | load wall (samples, contended VM) |
|---|---|---|---|
| B4 | PVQ1 | 0 | 33 ms |
| B4 | PVQ2 | **0** (0 blocks) | 98–475 ms |
| B8 | PVQ1 | 0 | 16 ms |
| B8 | PVQ2 | **0** (0 blocks) | 2–92 ms |

Stated precisely, because the headline needs care: **PVQ1 also decodes
nothing at load** — it never decodes at all; it bit-extracts per access
forever. So "PVQ1 grows linearly, PVQ2 stays flat" is *not* true of decode
work in the PVQ1 design. What PVQ2 buys, exactly:

1. Against a **decode-on-load** design (e.g. CPAK + per-tensor Huffman,
   which must decode the whole stream before the first token — measured
   earlier at ~+1.2 s per ~0.5 MB of payload), PVQ2's startup decode is
   **0 bytes at any model size**, and its *resident decoded set* is
   **bounded by a constant** (≤ 8 blocks ≈ ≤ 512 KiB) instead of O(N).
2. PVQ2's load wall has no O(N) decode component; the samples above are
   file-read + header parse only (the spread is VM contention, not size).

The remaining O(N) residency in *both* PVQ formats as implemented: the
packed payload itself is held as the loaded file body (~374 KB at 1M
params → ~375 MB at 1B). Bounding that too requires a paged/mmap loader
(the MISSION-03 CPAK page cache is the existing proof of that pattern);
it is future work, flagged in §6.

### Peak RAM and the decode bound (generation: context 64, batch 1, 32 tokens)

| cell | format | peak RSS (VmHWM), 2 runs | decoded-block cache high-water |
|---|---|---|---|
| B4 | PVQ1 | 6,288 / 6,352 kB | — (no decode) |
| B4 | PVQ2 | 7,052 / 6,352 kB | **345,856 B** (bound 524,288) |
| B8 | PVQ1 | 6,084 / 5,968 kB | — |
| B8 | PVQ2 | 6,876 / 6,752 kB | **230,528 B** (bound 524,288) |

Same RAM class as PVQ1 (~6–7 MB), ~+0.7 MB worst case, accounted for by the
decoded cache (≤ 512 KiB) plus directory structures. Eval RSS (8 windows):
PVQ1 9,436 / 9,176 kB vs PVQ2 9,512 / 9,324 kB — same class again.

Decode counters (deterministic, identical across runs): generation touches
65/66 blocks (B4) and 55/56 (B8) — one block per model is never touched by
generation. Events: B4 2,080 per 32 tokens (65 per token), 11,569,152 B of
plain-equivalent material decoded per generation; B8 1,760 events,
3,856,384 B. Eval (8 windows): B4 528 events = 66 blocks × 8 windows,
peak resident 411,136 B — still under the 512 KiB bound, but note the
pattern: **a full-window forward pass sweeps every block, so an 8-block LRU
re-decodes each block once per pass**. The bound holds; the thrash is the
speed cost below.

### Speed — PVQ2 is slower; the mechanism is identified

Greedy generation, same conditions, wall tok/s on this contended VM
(absolute values are contention-noisy; ranges over 2 runs):

| cell | PVQ1 | PVQ2 |
|---|---|---|
| B4/K4096 | 0.269–0.351 | 0.051–0.056 |
| B8/K256 | 0.544–1.193 | 0.097–0.106 |

Wall ratios (~5–10×) overstate the cost because contention worsened over
the measurement session; CPU time per B4 generation is ~15–20 s (PVQ1) vs
~35–40 s (PVQ2), i.e. **≈2× CPU**, all of it the re-decode-per-pass above:
65 block decodes per token, each re-extracting up to 8,192 indices. A cache
sized to one full tensor sweep (or per-tensor pinning during a matmul)
would remove most of it at the price of a larger bound (one full sweep at
1M params = the whole 374 KB payload decoded; at 100M+ params that stops
being small, which is exactly the trade PVQ2 was built to refuse). Left as
the documented trade: **bounded residency, paid for in re-decode CPU.**

## 3. Memory decomposition at 1M (protocol amendment)

Fixed conditions for every measurement in this report: **context 64 (the
family window), batch 1, 32 greedy tokens, prompt "Alice was"**.
Decomposition of the PVQ2 B4 generation peak (VmHWM 7,052 kB, run 1):

| component | bytes | basis |
|---|---|---|
| (a) weight residency: codebook | 16,384 | file accounting |
| (a) weight residency: header incl. block directory | 10,813 | file accounting |
| (a) weight residency: decoded-block cache (high-water) | 345,856 | instrumented counter |
| (a′) packed index payload, resident as loaded file body | 373,586 | file accounting (outside (a) by the amendment's definition; listed so nothing is hidden) |
| (b) activations at ctx 64 × batch 1 | ≈ 1,245,184 | analytic upper bound: simultaneously-live buffers in pvq_forward ≈ t·(13·width + vocab) f64 = 64·(1,664+768)·8 |
| (b) KV cache | **0** | this runtime has no KV cache — every token recomputes the full window |
| (c) measured total peak (VmHWM) | 7,221,248 (7,052 kB) | /proc |
| (r) remainder = (c) − (a) − (a′) − (b) | ≈ 5,229,000 (≈ 5.0 MiB) | runtime baseline: binary, libc, tokeniser structures, allocator |

Cross-check: load-only (`--info`) VmHWM for the same file is 5,232 kB,
which independently measures baseline + codebook + header + payload with
no cache and no activations — consistent with (r) + (a′) + codebook +
header ≈ 5,630 kB to within allocator variance (~7%). The would-be KV
cache, if this runtime had one, is 2·layers·ctx·width·8 B = 524,288 B at
this size — reported as a formula, not a measurement, because the cache
does not exist here.

Same decomposition, other cells (run-1 VmHWM; (b) identical — same model):

| cell/format | (a) total | (a′) payload | (c) VmHWM | (r) remainder |
|---|---|---|---|---|
| B4 PVQ1 | 24,981 | 373,824 | 6,288 kB | ≈ 4.7 MiB |
| B4 PVQ2 | 373,053 | 373,586 | 7,052 kB | ≈ 5.0 MiB |
| B8 PVQ1 | 10,641 | 124,608 | 6,084 kB | ≈ 4.7 MiB |
| B8 PVQ2 | 242,958 | 123,775 | 6,876 kB | ≈ 5.2 MiB |

The split the amendment asks for is visible: **bounded weight residency
(a) is 25–373 KB; the bulk of the ~6–7 MB total is the runtime baseline
(r) and the analytic activation bound (b), neither of which depends on
the index format.**

## 4. Block-size sensitivity (IB = 32,768)

| cell | blocks | coded | index stored | file total | vs IB 8192 |
|---|---|---|---|---|---|
| B4 IB 8192 | 66 | 9 | 373,586 | 400,783 | — |
| B4 IB 32768 | 54 | 9 | 373,586 | 400,392 | −391 B |
| B8 IB 8192 | 56 | 18 | 123,775 | 136,205 | — |
| B8 IB 32768 | 54 | 18 | 123,918 | 136,290 | +85 B |

Identical coded sets and near-identical bytes: the coding wins live in
small tensors that form a single block at either size, and the large
tensors stay plain at either size. Block size is therefore a *cache/RAM*
knob (at IB 32768 the decoded bound would be 8 × 256 KiB = 2 MiB), not a
size knob. IB 8192 stands.

## 5. The scaling curve

### Fixtures

Same family as the medium (vocab 768, seq 64, untied embeddings, f32
binary checkpoints, tokeniser borrowed from m3000 via `--merges-from`,
trained briefly on `datasets/prepared/english-books.txt` — scaling
fixtures, not capability candidates):

| fixture | config | params | training |
|---|---|---|---|
| 1M (medium, existing) | width 128, 4 layers, 4 heads | 996,864 | 600 steps, batch 16 (the real m3000) |
| ~4M | width 256, 5 layers, 8 heads | 4,352,256 | 48 steps, batch 16, lr 0.003 |
| ~16M | width 512, 5 layers, 16 heads | 16,563,456 | 24 steps, batch 8, lr 0.003 |
| ~48M | width 768, 7 layers, 24 heads | 50,774,784 | 24 steps planned — **not trained, see below** |

Status at time of writing: the 4M and 16M trainings are **still running**
on this shared VM (their checkpoints land in this tree as `fix4m.cmodel` /
`fix16m.cmodel`; an automated pipeline in `sweep-pipeline.sh` quantises
and measures each the moment it appears, logging to `sweep.log`). The
measured sweep therefore contains the 1M point in full; the larger points
are given as **fitted projections** from the 1M rates and the
architecture's scaling laws, and the pipeline's measured rows can be
dropped into the same table when they land.

Why 48M was not trained: cost model from measured anchors. A 4M training
step (batch 16) costs ≳ 6 s CPU on this VM and the corpus encode ~31 s
CPU; step cost scales ~linearly with params, so 48M ≈ ≳ 72 s CPU/step ×
24 steps ≈ 0.5 core-hour of training — but the binding constraint is the
B4/K4096 k-means: its cost is blocks × K × B × rounds, i.e. strictly
proportional to params at fixed recipe; the 1M B4 quantisation took
~15 core-minutes in the PVQ session, so 48M B4 ≈ **~12 core-hours**, and
at the ~5–7% CPU share this VM currently grants one tenant that is
**7–10 days of wall time**. B8/K256 at 48M (≈ 48× the 1M B8 cost,
~1–1.6 core-hours) is ~1–2 days of wall. Neither fits this session; the
task's own fallback (report with projections) applies. The 16M B4
k-means (~4 core-hours) is likewise expected to outlast the session even
if its training lands.

### Measured point (1M) and fitted growth story

Measured at 1M (PVQ2): artifact 400,783 B (B4) / 136,205 B (B8) →
2.49 / 7.32 params/byte; decoded at startup 0; decoded cache ≤ 512 KiB
bound (345,856 / 230,528 B observed high-water in generation);
weight residency (a) 373,053 / 242,958 B; total gen VmHWM ~6.4–7.1 MB.

How each quantity grows with parameter count N (fitted from the format's
construction, anchored at the measured 1M point):

| quantity | growth | why |
|---|---|---|
| codebook | **O(1)** | K and B are recipe constants: 16,384 B / 2,048 B at any N |
| startup index decode (PVQ2) | **O(1) = 0** | loader decodes nothing, by construction, at any N |
| decoded-block cache residency | **O(1), bounded** | ≤ 8 blocks × 64 KiB = 512 KiB hard bound, any N |
| block directory | O(N) with a tiny constant | one ~33 B line per 8,192 indices ≈ 0.002 B/param (~0.2% of payload) |
| artifact bytes / index payload | **O(N)** | 0.375 B/param (B4) / 0.124 B/param (B8) of payload; entropy coding adds ~nothing (§2) |
| packed payload residency (as implemented) | O(N) | the loaded file body is held in memory; bounding this needs a paged loader (§6) |
| activations (b) | O(ctx · width) | grows with width/depth choices, not with N directly; 1.19 MiB at width 128 → ~5.25 MiB at width 768 (analytic, same formula) |
| KV cache | 0 (would be 2·L·ctx·width·8 B) | no KV cache exists in this runtime |
| generation speed | O(1/N) per token | every token gathers/mat-muls all weights in this scalar runtime |
| runtime baseline (r) | O(1) | ~5 MB, measured |

### Projections at larger sizes (LABELLED PROJECTIONS, from the 1M rates)

| size | artifact B8 | artifact B4 | params/byte B8 / B4 | decoded at startup | decoded cache | directory | (a) weight residency B8 |
|---|---|---|---|---|---|---|---|
| 4M | ~0.59 MB | ~1.75 MB | 7.32 / 2.49 | 0 | ≤ 512 KiB | ~18 KB | ~0.27 MB |
| 16M | ~2.37 MB | ~6.98 MB | 7.32 / 2.49 | 0 | ≤ 512 KiB | ~72 KB | ~0.35 MB |
| 48M | ~7.1 MB | ~20.9 MB | 7.32 / 2.49 | 0 | ≤ 512 KiB | ~0.21 MB | ~0.56 MB |
| **1B** | **~137 MB** | **~402 MB** | 7.32 / 2.49 | **0** | **≤ 512 KiB** | ~4 MB | **~4.6 MB** |

At 1B params the honest summary of these projections: the *decoded*
working set and startup stay flat (that was the design goal, and it is
structural, not fitted), weight residency (a) stays in single-digit MB,
but the artifact — and, as implemented, its in-memory payload copy — is
O(N): ~137 MB even at B8/K256 rates. Total generation RAM at 1B as
implemented ≈ payload (~124 MB at B8) + (a) + activations (~5 MB at
width 768) + baseline (~5 MB) ≈ ~140 MB; with a paged payload loader it
would approach (a) + (b) + baseline ≈ 15 MB. Both figures are
projections from a 1M-param anchor.

**Fixture caveat (required):** brief-trained weights' index entropy may
differ from fully-trained models', so params/byte at scale is indicative
only. The RAM and startup curves are architecture-determined (cache
bound, loader construction) and do not depend on the weights' statistics.

## 6. Limitations and honest edges

- PVQ2 costs bytes (+0.5–0.7%) and CPU (~2×) at 1M params in exchange for
  a constant decoded bound. At this size PVQ1 is the better artifact on
  every axis except the residency *guarantee*; PVQ2's case is entirely
  about scale (a decode-on-load design at 1B would decode ~124–375 MB
  before the first token; PVQ2 decodes 0 and never holds more than
  512 KiB decoded).
- The bounded cache thrashes on full-window sweeps (every block
  re-decoded once per forward pass — counters in §2). A two-level policy
  (pin the current tensor's blocks during its matmul, LRU across
  tensors) would cut decode events ~8× at the same bound; not built.
- Neither PVQ format bounds the *packed payload's* residency (held as
  the file body string). The MISSION-03 CPAK page cache proves the
  paging pattern; porting it to PVQ is the natural next step and is
  required before the "bounded RAM at 1B" story is complete.
- Load wall times and tok/s in this report were measured on a VM shared
  with ~8 other heavy tenants; absolute values carry ±50%+ noise. The
  counters (bytes, events, high-waters) are exact and deterministic.
- Identity: PVQ2 ≡ PVQ1 ≡ the quantised reconstruction. Nothing here
  says anything about fidelity to the f64 model beyond the PVQ report's
  +0.108 / +0.674.

## Files in this tree

- `runtime/packedvq.cor` — PVQ1 + PVQ2 runtime (loader, bounded block
  cache, instrumentation).
- `tools/vqpack2.cor` — quantiser (unchanged recipe from pandora-vqrt).
- `tools/vqpack3.cor` — PVQ1 → PVQ2 converter with exhaustive verification.
- `tools/pvqrun.cor`, `tools/pvqrun2.cor` — runners (pvqrun2 adds the
  decode counters and `--info`).
- `m-b4k4096.pvq/.pvq2`, `m-b8k256.pvq/.pvq2`, `*-ib32k.pvq2` — artifacts.
- `examples/lm_scale4m.cor`, `lm_scale16m.cor`, `lm_scale48m.cor` —
  scaling fixture declarations.
- `measure2.sh/.log`, `convert.log`, `convert32k.log`, `sweep-pipeline.sh`,
  `sweep.log`, `train-fixtures.log`, `train16m.log` — measurement and
  training logs (raw evidence).
- `REPORT-PVQ1.md` — the predecessor PVQ report, preserved verbatim.
