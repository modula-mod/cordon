# Density Programme — COMPOSITION DRIVER (G-D4 preparation) + OUTLIER-SPLIT stage design

Branch `density/entropy-o1` · Tools: `tools/density/compose/`
Run artefacts: `/root/cordon-diagnosis/runs/engines/density-next/`
Recovery: `/root/cordon-diagnosis/runs/engines/RECOVERY-DENSITY-NEXT.md`

## 1. The driver

`compose` (compose.cor + compose_lib.cor, compiled with
`tools/density/entropy/entropy_lib.cor`) threads stage artefacts in
the spec's fixed order and produces the Guardian ledger line
mechanically from stage manifests:

```
factorise -> sparsity -> outlier-split -> quantise -> dictionary
  -> entropy -> guardian
```

Each stage record carries: parameters, state, claim label, bytes in,
bytes out, sha256 in, sha256 out. A stage that has not run is QUEUED
and passes bytes through unchanged — and the record SAYS so, so a dry
run can never be misread as a composed artefact. The composition's
claim is computed from the applied stages (weakest wins), never
asserted: entropy is (a) over its input only and launders nothing.

**The quantise stage's scale rule is a recorded parameter, not a
constant.** Evidence (2026-12-31 01:25): int4clip fails capability on
the real checkpoint at all group sizes (NLL delta +3.12, battery
0/50), and the measured culprit is the p99.9 CLIP rule on a
heavy-tailed checkpoint — not the 4-bit width. A driver that
hard-codes the rule hard-codes the failure. The rule string
(`--rule clip-p99.9`, `--rule maxabs`, ...) is written into the stage
manifest and the ledger line verbatim, so every candidate the
Guardian ever judges names the rule that produced it.

## 2. Dry-run evidence (samples only — nothing here is a result)

`compose dryrun` over <= ~3 MiB samples of the streams that exist
(int4clip-g64 packed payload, nibble mode; int8g512 payload, byte
mode), head stages QUEUED, quantise UPSTREAM with its rule recorded,
entropy APPLIED with in-driver sha256 round-trip verification:

| Sample | In (B) | After ENT1 (B) | Ratio | Round-trip |
|---|---|---|---|---|
| int4-g64 payload sample | 3,145,728 | 2,749,907 | 0.8742 | sha256 verified in-driver |
| int8 codes sample | 2,914,864 | 2,610,498 | 0.8956 | sha256 verified in-driver |

Ledger lines were produced mechanically (files:
`density-next/dry-i4/ledger-line.txt`, `dry-i8/ledger-line.txt`) with
`scope=SAMPLE`, `stored_density=n/a(sample)` — full-model params over
sample bytes would be a fictitious density, and the driver now
refuses to print one — `battery=UNMEASURED`, `verdict=DRY-RUN-NOT-
SUBMITTED`. The full G-D4 run is the same command shape at scope FULL
on the full artefact, and it waits (section 4).

## 3. OUTLIER-SPLIT — designed, costed, NOT built, NOT run

A quantise-companion stage, placed immediately before quantise: the
top-k largest-|w| weights are extracted from the FP32 master into an
exact side file; the bulk quantises without them; reconstruction
dequantises the bulk and scatters the side values back at their
indices (bit-exact for those k weights).

**Why: the measured distribution.** FP32 sample of the pristine
checkpoint (3,000,000 weights, three segments): max |w| 4.4014
(full-set figure ~4.48), p99.9 = 0.1770, p99 = 0.1324, mean |w|
0.0399. The tail is a continuum, not a few monsters — but the range
arithmetic is decisive:

| top-k | k | threshold | bulk max after removal | range cut | side file (u32 idx) | side file (varint idx) | side as % of int4-g64+ENT1 artefact (9,835,997 B) |
|---|---|---|---|---|---|---|---|
| 0.01% | 1,969 | 0.9389 | 0.9387 | 4.7x | 15,784 B | 11,846 B | 0.16% / 0.12% |
| 0.1% | 19,692 | 0.1770 | 0.1770 | 24.9x | 157,568 B | 118,184 B | 1.60% / 1.20% |
| 0.5% | 98,460 | 0.1455 | 0.1455 | 30.2x | 787,712 B | 590,792 B | 8.01% / 6.01% |
| 1% | 196,920 | 0.1324 | 0.1324 | 33.2x | 1,575,392 B | 1,181,552 B | 16.02% / 12.01% |

Side-file byte model (all counted): 32 B header (magic, k, N,
threshold, bulk sha256) + sorted index stream (raw u32 = 4 B each, or
delta-varint modelled at 2 B each at these gap sizes; the index
stream may itself be ENT1-coded — permitted, lossless, gain not
claimed in this model) + k x f32 exact values, raw (mantissa bytes
are near-random; no coding gain claimed). An N-bit bitmap
(2,461,510 B) loses to the index list for all k <= ~2% of N
(crossover k ~ 410,246 at 6 B/outlier) and is not used. The top-k
carry little |w| mass (top 0.1% = 1.11% of total |w| in sample) —
what they carry is RANGE: they force the quantiser's scale ~25x
coarser than the bulk needs. Note the clip rule was already, in
effect, sacrificing exactly this top slice's range (programme clip
threshold 0.2062, full-set) — by saturating those weights into the
top bin. The side channel keeps them exact instead, at ~1.2–1.6% of
the artefact's bytes at k = 0.1%.

**Design decisions recorded:** split granularity defaults to global
(per-group scales are computed on the reduced bulk afterwards; a
per-tensor split is a variant to state at evaluation time, not
silently mix); k is a swept parameter (the tail has no natural cut);
the stage's stored values are exact (a) but the composition remains
(b) — the side channel must never be described as making the artefact
lossless. **Evaluation is a grid, not a point:** rule x topk, each
cell a separate Guardian candidate with battery + loss. Whether a
~25x finer bulk scale makes 4 bits capability-preserving is an
empirical question this design does not prejudge.

## 4. The queue (nothing below was run; all of it waits)

1. **Full G-D4 composition run** — waits for: Guardian G-D0 and the
   frontier verdict on int4clip-g64+ENT1; Factorisation/Sparsity
   curves (G-D3); a Dictionary exact artefact (G-D2). The driver is
   ready; the run is one command at scope FULL.
2. **int4maxabs-g64 diagnostic** (scale programme) — decides whether
   4 bits survives under a different scale rule; sets the quantise
   rule variable's default for the grid in (3).
3. **OUTLIER-SPLIT build + rule x topk evaluation grid** — behind
   (2), by the evidence order: if maxabs alone rescues int4, the side
   channel is measured against that, not against the clip failure.
4. **ENT1 over int4clip-g128 / int2mean-g64 / int1mean-g64
   payloads** (owed from the Entropy results) — behind the scale
   programme landing those artefacts; the coder applies unchanged.
5. **ENT2 order-1 coder — NOT queued.** Measured out
   (docs/v1/DENSITY-ENTROPY-O1.md): H1 ~= H0 on both pipeline
   streams and every design point loses after table cost. Closed.
