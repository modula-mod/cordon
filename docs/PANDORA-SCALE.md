# Pandora Scale

Andrei's name (2026-12-26) for Cordon's extreme-compression work:
pushing trained models below one byte per parameter — quantisation
widths, scale estimation, group-wise scales, entropy coding of the
packed stream, and beyond that the ESSENCE-20T territory where a
byte stops storing weights and starts naming regenerated ones.

Method (the ESSENCE loop): identify what damaged the intelligence,
fix it, then measure again. Loss is never the only measure — answer
quality (genqual batteries, greedy agreement with the f64 oracle)
is reported alongside, calibration choices are made on separate
calibration data (never the frozen evaluation corpus), and all
metadata (scales, headers, dictionaries) is counted in artifact
sizes. No hidden bytes.

## First measurement: the quantisation cliff (2026-12-26)

Medium model, 996,864 parameters, f64 reference held-out
4.736843261253657 (evalproto-1). CPAK packed artifacts, evaluated
as the exact packed bytes:

| bits | params/byte | bytes | held-out | deviation |
|-----:|------------:|------:|---------:|----------:|
| 8 | 1 | 1,006,524 | 4.7383 | +0.0014 |
| 4 | 2 | 507,984 | 4.8269 | +0.0901 |
| 2 | 4 | 258,721 | 6.9737 | +2.2368 |
| 1 | 8 | 134,142 | 5.9479 | +1.2111 |

Finding: 1-bit beats 2-bit at half the size — the damage was the
scale rule, not the width. The 2-bit path inherited scale = maxabs
(one outlier weight sets the step for a whole tensor; ~98% of
weights round to zero; 6.9737 is statistically random for a
1024-token vocabulary, ln 1024 = 6.93). The 1-bit scheme scales by
mean(|w|), which outliers cannot hijack. Below 4 bits, how the
scale is estimated matters more than the bit count. Note also:
1-bit "winning" means less damaged, not good — 5.9479 is still
1.21 of loss surrendered.

## What would count (Andrei, 2026-12-26 22:48)

Compression and parameter counts are not the achievement and
never earn an AGI claim on their own. The achievement that would
matter: intelligence that rivals frontier models on ordinary
hardware. The evidence bar, in Andrei's words: unfamiliar
problem-solving, generalisation across domains, reliable
reasoning, and learning new skills — independently benchmarked
against Claude and other leading models. A "30T label" is a
storage statistic; capability demonstrated on problems the
system has never seen is the claim, and only that.

## Targets (Andrei, 2026-12-26 22:40)

Today's best honest point is ~8 nominal parameters per byte
(1-bit, before metadata). Even perfect 1-bit packing of 10T
independent weights needs 1.25 TB — quantisation alone cannot
reach the targets; it is the first multiplier, not the answer.

- Milestone: **10,000 parameters per byte** — 10T in 1 GB.
- Stretch: **100,000 parameters per byte** — 100T in 1 GB.
- Current campaign (Andrei, 2026-12-26 23:21): **20–50 parameters
  per byte** with measured capability — the interim band between
  today's deepest point (14.78 at +1.594) and the structural
  regime.
- The ladder (Andrei, 2026-12-26 23:41), each step gated on the
  previous step being PROVEN — ratio and capability together:
  20–50 proven -> **100,000** params/byte (100T in 1 GB) ->
  **500,000** (500T in 1 GB) -> **1,000,000** (10^15 represented
  parameters in 1 GB). At 1,000,000 the programme's foundation
  work is complete: "then everything is ready for modula" — the
  Cordon core becomes the intelligence foundation Modula and the
  Moliboos are built on.

The leap must come from structure, in Andrei's order: shared
weights, generated parameters, sparse specialists, compact
knowledge storage. Every experiment reports three measurements
separately — stored bytes, active RAM, capability (loss plus
answer quality) — so a gain in one cannot hide a loss in another.

## The fixed cliff (2026-12-26, later)

Same model and protocol; best configuration per width, selected
on calibration data (english-books) only; artifact bytes include
all metadata; answer quality = greedy 16-token agreement with the
f64 oracle (48 tokens; the oracle itself scores 0/16 on
genqual-1, so agreement measures fidelity, not skill).

| width | configuration | bytes | eff. bits/param | held-out | deviation | agreement |
|------:|---------------|------:|----------------:|---------:|----------:|----------:|
| 8 | maxabs | 1,006,524 | 8.08 | 4.7383 | +0.0014 | 24/48 |
| 4 | clip (p99.9) | 507,991 | 4.08 | 4.8096 | +0.0727 | 7/48 |
| 4 | maxabs (baseline) | 507,984 | 4.08 | 4.8269 | +0.0901 | 3/48 |
| 2 | group-64, per-group mean | 321,326 | 2.58 | 5.0515 | +0.3146 | 3/48 |
| 2 | maxabs (broken baseline) | 258,721 | 2.08 | 6.9737 | +2.2368 | 0/48 |
| 1 | mean | 134,142 | 1.08 | 5.9479 | +1.2111 | 3/48 |

The 2-bit damage fell 7x (+2.2368 -> +0.3146): the cliff was the
scale estimator, never the bit count. The single biggest
quality-per-byte change was per-tensor maxabs -> mean at 2 bits
(+0.5046 at identical bytes); group-wise mean scales refine it.
At 4 bits the winner reverses (clip beats mean); at 1 bit clip is
catastrophic — a binary magnitude must sit near mean(|w|).

Entropy headroom, measured: the int4 symbol stream has entropy
2.34 bits per nibble, so a CAP-style per-tensor Huffman layer
projects int4 to ~300,716 B at unchanged +0.0901 — smaller than
every raw 2-bit artifact at far better quality. Projected
champion: 4-bit + entropy coding (next build).

Honest caveat: even int8 holds only 24/48 of the oracle's greedy
tokens. Loss proximity is not behavioural identity; below 8 bits
we store a smaller relative, not a copy.

## Structural experiment 1: shared-weight dictionary (2026-12-26)

Vector quantisation of weight blocks: one shared codebook, every
block stored as an index. Medium model, frozen corpus, storage
counted in full (indices + codebook + header). Int8-codebook
variant (an f32 codebook costs at most +0.007 more deviation):

| block | dictionary | bytes | params/byte | deviation |
|------:|-----------:|------:|------------:|----------:|
| 4 | 4096 | 391,240 | 2.55 | +0.108 |
| 4 | 256 | 251,272 | 3.97 | +0.256 |
| 8 | 4096 | 220,712 | 4.52 | +0.264 |
| 8 | 256 | 127,688 | 7.81 | +0.674 |
| 16 | 4096 | 160,024 | 6.23 | +0.534 |
| 16 | 256 | 67,432 | 14.78 | +1.594 |

Block-sharing beats the quantisation ladder at two operating
points: B4/K4096 is 23% smaller than int4 at comparable damage
(+0.108 vs +0.090), storing only 16,384 unique values — 1.6% of
the model. B8/K256 strictly dominates int1 (smaller and less
damaged). Findings: the codebook is nearly free (indices
dominate the bytes), sharing wins with a large dictionary
relative to block size, and every cell hit the 25-round Lloyd
cap still improving, so these deviations are pessimistic bounds.
Caveat: peak RAM (~125 MB) was measured through the f64 oracle
path, not a packed-VQ runtime. Natural composition: entropy-code
the index stream, and VQ + group-wise scales on the residual.

## Packed dictionary runtime (2026-12-27)

The PVQ runtime executes the dictionary model directly from
shared patterns — matmul gathers centroid blocks into a <=B
scratch, no dense weight tensor ever exists. Correctness is
exact: held-out identical to the dense reconstruction at full
precision (delta 0.0; accumulation order matches by
construction), greedy generations byte-identical.

| cell | real file bytes | params/byte | peak RAM (gen) | speed | teacher-forced agreement |
|------|----------------:|------------:|---------------:|------:|-------------------------:|
| B4/K4096 | 398,805 | 2.50 | ~6.1 MB | ~1.1 tok/s | 74/128 |
| B8/K256 | 135,249 | 7.37 | ~6.0 MB | ~2.1 tok/s | 13/128 |

Comparisons, same conditions: dense reconstruction peaks at
~125 MB (PVQ is ~20x under it, and under CPAK int8's ~8.1 MB);
CPAK int8 generates at ~4.1 tok/s. Honest read: RAM is the win,
speed is not — PVQ pays index extraction and gather per segment
where CPAK dequantises a row once. Accounting note: the real
self-contained header costs ~8.6 KB vs the 1 KB flat estimate in
the grid above (payload bytes matched exactly); real-file
params/byte is therefore 2.50 / 7.37 for these cells.

## Entropy-packed int4 — and the high-fidelity verdict (2026-12-27)

Per-tensor canonical Huffman over CPAK payloads (tables counted
in every total; lossless, proven by payload byte-compare,
identical held-out, and identical agreement counts):

| configuration | bytes | deviation | teacher-forced agreement | peak RSS |
|---------------|------:|----------:|-------------------------:|---------:|
| int8 + Huffman | 834,450 | +0.0014 | 97.4% | 10,664 kB |
| int4 clip + Huffman | 374,225 | +0.0727 | 70.9% | 9,492 kB |
| int4 maxabs + Huffman | 309,568 | +0.0901 | 52.1% | 9,628 kB |
| int2 group-64 mean | 321,326 | +0.3146 | 28.5% | 9,320 kB |
| int1 mean | 134,142 | +1.2111 | 15.0% | 9,188 kB |

Andrei's pending comparison, decided: **entropy-packed int4
takes the high-fidelity crown from the dictionary.** int4
maxabs+Huffman (309,568 B, +0.0901) is smaller AND less damaged
than B4/K4096 (398,805 B, +0.108); int4 clip+Huffman (374,225 B,
+0.0727, 70.9% agreement) is smaller, less damaged, and agrees
more. It also dominates group-wise int2 on every axis. The
dictionary's territory is the deep end (params/byte, native
execution at ~6 MB RAM), not high fidelity. Huffman is storage
coding only: resident memory after load equals the uncoded
artifact; the cost is a one-time ~1.2 s load decode.

## Standing designations (Andrei, 2026-12-27)

- **Entropy-packed int4 is the high-fidelity reference** — the
  standard artifact when fidelity matters most.
- **Packed dictionary execution is the research path for extreme
  compression** — where the ladder beyond ~8 params/byte is
  climbed.
- Distinction of record: dictionary inference is identical to
  its QUANTISED RECONSTRUCTION, not to the original f64 model —
  the deviation from f64 (+0.108 at B4/K4096) stands and is never
  blurred by the bit-identity result.
- RAM honesty: int4 wins on size and fidelity but not quite on
  peak RAM (9,628 kB for int4 maxabs+Huffman vs 9,320 kB for
  group-wise int2, resident paths).
- Next build, directed: entropy-coded dictionary indices, block
  by block, so a larger model never needs to decode its entire
  index stream at startup (bounded, paged decode — the CAP block
  discipline applied to indices).

## Completed experiments (2026-12-26, all three landed)

- Robust scales (mean / clipped) at 2 and 4 bits with the
  per-tensor layout; maxabs remains the default and existing
  artifacts stay byte-identical. **Done** — see "The fixed cliff"
  above (int4 clip +0.0727; the scale rule, not the bit width,
  was the cliff).
- Entropy headroom of the int8/int4 symbol streams (measurement
  first: what a CAP-style Huffman layer could still recover).
  **Done** — the layer is built and shipped in v1.8.5; see
  "Entropy-packed int4" above (int4 clip + Huffman = 374,225 B
  at the uncoded +0.0727, tables counted, lossless).
- Group-wise quantisation: groups of 32 / 64 / 128 weights with
  per-group scales, scale metadata counted in the artifact size,
  clipping thresholds chosen on calibration data
  (datasets/prepared/english-books.txt), final quality measured
  on the frozen corpus plus genqual answer quality. **Done** —
  see "The fixed cliff" above (int2 group-64 mean +0.3146 at
  321,326 B, metadata counted).

## The deep frontier (2026-12-27, 60-round Lloyd, full accounting)

| deviation | params/byte | cell | artifact |
|---:|---:|---|---:|
| +0.534 | 6.92 | B16/K4096 | 144,075 B |
| +0.856 | 11.01 | B16/K1024 | 90,548 B |
| +1.231 | 15.74 | B32/K1024 | 63,336 B |
| +1.880 | 20.85 | B32/K512 | 47,812 B |
| +1.983 | 26.42 | B32/K256 | 37,736 B |
| +2.479 | 35.85 | B64/K256 | 27,806 B |

Records, kept separate (Andrei, 2026-12-27): the **experimental
maximum** is 35.85 represented params/byte (B64/K256, +2.479). The
**current point within the research quality budget** (deviation
at most +1.0) is 11.01 params/byte (B16/K1024, +0.856). The two
numbers answer different questions and are never blended.

Terminology discipline (Andrei, 2026-12-27): the frontier above is
a LOSS frontier. Smooth loss degradation is not smooth capability
degradation until answer-quality tests (teacher-forced agreement,
genqual) confirm it at the same points. Loss and answer quality
are reported as separate numbers, always.

Findings: Huffman on indices saves only 2-5% and is a net loss at
K4096 once its table is counted (Lloyd roughly equalises usage);
Huffman on the codebook reliably saves ~25%. Residual two-stage
dictionaries are dominated by a larger single stage. The measured
next lever is entropy-constrained clustering (joint rate-distortion
optimisation, ~2.7 wasted bits per index at B32/K256): target 20+
params/byte at no worse than the control's +0.856, with
teacher-forced agreement reported at the control, the best
in-budget point, and the deepest point.
