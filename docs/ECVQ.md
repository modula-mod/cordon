# Pandora Scale — Entropy-Constrained VQ (ECVQ)

**Question (Andrei's protocol):** optimise reconstruction quality
and the *actual number of encoded bits* jointly — entropy pressure
inside the clustering, not clustering first and compressing
afterwards. Control: plain Lloyd B16/K1024 = **11.01 params/byte
at +0.856**. Target: **20+ params/byte at deviation no worse than
+0.856**. Records kept separate per Andrei's instruction:
35.85 ppb remains the experimental maximum (plain Lloyd,
B64/K256, +2.479); 11.01 ppb at +0.856 is the current point
within the research budget. Loss and teacher-forced agreement
are reported as separate numbers throughout; neither is called
"capability".

**Method.** Tool `tools/vqec.cor` (this tree). Entropy-constrained
Lloyd: assignment minimises `distortion + lambda * (-log2 p_k)`,
`p_k` = cluster usage probability re-estimated every round from
the current assignment histogram (add-half smoothing,
`p_k = (count_k + 0.5) / (nblocks + 0.5K)`, so unused clusters
keep a finite, high rate cost); centroid step = usage-weighted
mean of assigned blocks (identical to plain Lloyd's mean).
lambda = 0 makes every rate cost exactly 0.0, reducing the
procedure to plain Lloyd operation-for-operation. 60 rounds,
same initialisation, same empty-cluster reseeding, same final
assignment pass as `tools/vqdeep.cor`. Final artifacts costed
exactly as in the deep campaign: Huffman-coded indices with the
actual usage distribution + K-byte length table + Huffman-coded
int8 codebook + 256 B table + flat 1 KB header — the true
encoded size (FULL total), never the fixed-width size.

Implementation note: the assignment scan uses two *exact* early
exits (a candidate whose rate cost alone, or whose partial
distance + rate cost, already reaches the incumbent best can
never be strictly better — all distance terms are >= 0 and
partial sums are monotone, ties included). The lambda = 0 cells
below reproduce the campaign's plain-Lloyd numbers digit-for-
digit, which is the proof the optimisation changes no result.

Toolchain note: this tree's own bootstrap build was OOM-killed
by machine-wide contention (dozens of sibling compiles on an
8 GB box); the tools were built with the pandora-deep tree's
fixpoint-verified `build/cordon` binary (identical sources —
this tree is an unmodified copy) and `vqdeep` recompiled from
this tree's source with the toolchain's exact g++ flags. The
control reproduction below is the substantive check.

## Control reproduction (gate — passed exactly)

`vqdeep` in this tree, B16/K1024, 60 rounds, plain Lloyd:

| quantity | campaign | this tree |
|---|---:|---:|
| baseline heldout | 4.736843261253657 | 4.736843261253657 |
| MSE/weight | 0.012313178593596751 | 0.012313178593596751 |
| dev (f32 codebook) | +0.8493529361554639 | +0.8493529361554639 |
| dev (int8 codebook) | +0.8564234490792852 | +0.8564234490792852 |
| FULL bytes | 90,548 | 90,548 |
| params/byte | 11.009232672173875 | 11.009232672173875 |
| index entropy | 9.757 bits | 9.75719794848106 bits |

Every digit matches. The ECVQ tool's lambda = 0 cells were then
required to reproduce the same numbers through the new code path:
B16/K1024 lambda = 0 in `vqec` gives dev +0.8564234490792852,
FULL 90,548 B, 11.009232672173875 ppb, MSE/weight
0.012313178593596751, index entropy 9.75719794848106 bits,
changed_last 25 — identical in every digit to both the campaign
and the in-tree `vqdeep` control (validate1.log). The early-exit
optimisation and the EC code path at lambda = 0 are therefore
proven result-preserving.

## Lambda sweep

All 20 cells ran (4 geometries x lambda in {0, 0.005, 0.015,
0.045, 0.135}, 60-round cap). Deviations are the int8-codebook
held-out deviation vs the f64 baseline 4.736843261253657;
bytes are the FULL true encoded size. "Rounds" below 60 means
the run converged (0 changed assignments) before the cap.

**B16 / K1024** (62,304 blocks — the control geometry)

| lambda | rounds | index entropy | MSE/weight | dev | FULL bytes | ppb | TF agree |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 0 | 60 | 9.757 | 0.012313 | +0.8564 | 90,548 | 11.01 | 94/2048 |
| 0.005 | 60 | 9.377 | 0.012389 | +0.8548 | 87,719 | 11.36 | 128/2048 |
| 0.015 | 45 | 7.268 | 0.013813 | +0.8502 | 71,723 | 13.90 | 99/2048 |
| 0.045 | 39 | 1.306 | 0.022973 | +1.5272 | 29,481 | 33.81 | 32/2048 |
| 0.135 | 21 | 0.083 | 0.027712 | +1.8362 | 19,233 | 51.83 | 13/2048 |

**B16 / K512** (62,304 blocks)

| lambda | rounds | index entropy | MSE/weight | dev | FULL bytes | ppb | TF agree |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 0 | 60 | 8.782 | 0.013824 | +1.1634 | 76,359 | 13.05 | 56/2048 |
| 0.005 | 60 | 8.454 | 0.013882 | +0.9204 | 73,890 | 13.49 | 81/2048 |
| 0.015 | 60 | 6.591 | 0.015155 | +0.8625 | 59,710 | 16.70 | 86/2048 |
| 0.045 | 21 | 1.087 | 0.023781 | +1.5344 | 20,954 | 47.57 | 24/2048 |
| 0.135 | 30 | 0.078 | 0.027746 | +1.8361 | 14,577 | 68.39 | 13/2048 |

**B32 / K1024** (31,152 blocks)

| lambda | rounds | index entropy | MSE/weight | dev | FULL bytes | ppb | TF agree |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 0 | 50 | 9.479 | 0.015885 | +1.2309 | 63,336 | 15.74 | 92/2048 |
| 0.005 | 54 | 9.215 | 0.015931 | +1.1806 | 62,407 | 15.97 | 133/2048 |
| 0.015 | 40 | 8.109 | 0.016350 | +1.2223 | 58,346 | 17.09 | 103/2048 |
| 0.045 | 18 | 3.137 | 0.020370 | +1.3881 | 38,619 | 25.81 | 16/2048 |
| 0.135 | 60 | 0.496 | 0.025581 | +1.6212 | 31,258 | 31.89 | 10/2048 |

**B32 / K512** (31,152 blocks)

| lambda | rounds | index entropy | MSE/weight | dev | FULL bytes | ppb | TF agree |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 0 | 60 | 8.599 | 0.017384 | +1.8801 | 47,812 | 20.85 | 32/2048 |
| 0.005 | 60 | 8.345 | 0.017429 | +1.7887 | 46,916 | 21.25 | 70/2048 |
| 0.015 | 51 | 7.202 | 0.017868 | +1.8588 | 42,609 | 23.40 | 46/2048 |
| 0.045 | 21 | 2.483 | 0.021763 | +1.5912 | 25,677 | 38.82 | 18/2048 |
| 0.135 | 60 | 0.412 | 0.025961 | +1.7833 | 19,306 | 51.63 | 9/2048 |

Notes on the sweep:

- **lambda = 0.005 improves all three measures at once in all
  four geometries** — fewer bytes, lower (or equal) held-out
  deviation, and higher teacher-forced agreement than plain
  Lloyd. The entropy pressure at this strength removes usage
  redundancy plain Lloyd wastes bits on, and lands in a
  different, better local optimum.
- **Deviation is not monotone in lambda, and weight-MSE does
  not track it.** B16/K512: deviation falls +1.163 -> +0.920 ->
  +0.863 as lambda goes 0 -> 0.005 -> 0.015 while MSE/weight
  *rises* 0.01382 -> 0.01388 -> 0.01515. B32/K512 at
  lambda = 0.045 (+1.591) is *less* deviating than at
  lambda = 0.015 (+1.859) and at lambda = 0 (+1.880), despite
  far higher weight-MSE. The shaped clustering changes which
  optimum Lloyd finds, not just the rate it pays.
- **High lambda collapses usage.** At lambda = 0.135 the index
  entropy falls to 0.08-0.50 bits (102-439 live clusters of
  512-1024; the rest of the mass sits on a handful of
  centroids). The artifact keeps shrinking, held-out deviation
  stays in the +1.6-1.8 band — and teacher-forced agreement
  falls below 1% (next section). The three numbers must travel
  together; any one alone would misdescribe these cells.

## ECVQ vs plain-Lloyd frontier (overlay)

Plain-Lloyd frontier (deep campaign, FULL totals):

| dev | ppb | cell |
|---:|---:|---|
| +0.534 | 6.92 | B16/K4096 |
| +0.856 | 11.01 | B16/K1024 |
| +1.231 | 15.74 | B32/K1024 |
| +1.489 | 15.20 | B16/K256 (dominated) |
| +1.880 | 20.85 | B32/K512 |
| +1.983 | 26.42 | B32/K256 |
| +2.479 | 35.85 | B64/K256 |

**ECVQ Pareto frontier** (no other measured point — plain or
ECVQ — is better on both axes):

| dev | ppb | cell |
|---:|---:|---|
| +0.8502 | 13.90 | B16/K1024 lambda 0.015 |
| +0.8625 | 16.70 | B16/K512 lambda 0.015 |
| +1.2223 | 17.09 | B32/K1024 lambda 0.015 |
| +1.3881 | 25.81 | B32/K1024 lambda 0.045 |
| +1.5272 | 33.81 | B16/K1024 lambda 0.045 |
| +1.5344 | 47.57 | B16/K512 lambda 0.045 |
| +1.7833 | 51.63 | B32/K512 lambda 0.135 |
| +1.8361 | 68.39 | B16/K512 lambda 0.135 |

Cell-by-cell against the plain frontier, the bend is visible:

- At ~11 ppb the control point (11.01, +0.856) is dominated
  by ECVQ (11.36, +0.855) and far exceeded by (13.90, +0.850):
  the same deviation now buys 26% more ratio.
- At ~16-17 ppb, plain Lloyd sits at +1.23 (B32/K1024) to
  +1.49 (B16/K256); ECVQ sits at +0.863 (16.70 ppb) — the
  deviation at this ratio fell by ~0.4-0.6.
- At ~26 ppb, plain is +1.983 (B32/K256); ECVQ is +1.388
  (25.81 ppb) — 0.59 lower.
- At ~35 ppb, plain's deepest point is +2.479 (B64/K256, the
  previous experimental maximum); ECVQ is +1.527 (33.81 ppb)
  and +1.534 at 47.57 ppb — roughly 0.95 lower at comparable
  and greater ratios.
- ECVQ's own dominated cells are also informative: B32/K512
  lambda 0.045 (38.82, +1.591) is dominated by B16/K512
  lambda 0.045 (47.57, +1.534); the mid-lambda B32/K512 cells
  (21-23 ppb, +1.79-1.86) are dominated by B32/K1024
  lambda 0.045 (25.81, +1.388).

The frontier bent — most strongly exactly where the campaign
said the waste was: the index stream. Index entropy fell from
9.76 to 7.27 bits at the control geometry (lambda 0.015) at
equal deviation, and the sub-+0.87 region of the map, which
ended at 11.01 ppb under plain Lloyd, now extends to
16.70 ppb.

## Teacher-forced agreement (separate from loss)

Protocol: tools/tforce.cor's — 32 prefixes x 64 positions from
the frozen heldout corpus, identical prefixes to both models,
per-position argmax agreement of the int8-codebook
reconstruction against the f64 reference (2,048 positions).

The three required points:

| point | dev | ppb | TF agreement |
|---|---:|---:|---:|
| Control (B16/K1024, lambda 0) | +0.8564 | 11.01 | 94/2048 = 4.59% |
| Best sub-+0.86 point (B16/K1024, lambda 0.015) | +0.8502 | 13.90 | 99/2048 = 4.83% |
| Deepest point (B16/K512, lambda 0.135) | +1.8361 | 68.39 | 13/2048 = 0.63% |

What the full sweep adds (agreement is in every sweep row
above; the patterns matter):

- **Agreement peaks at lambda = 0.005 in every geometry**
  (94->128, 56->81, 32->70, 92->133 vs lambda = 0 — gains of
  +36% to +119%), the same lambda that improves bytes and
  deviation simultaneously. The highest agreement measured
  anywhere in the sweep is B32/K1024 lambda 0.005:
  133/2048 = 6.49% (dev +1.181, 15.97 ppb).
- **Agreement does not track deviation across geometries.**
  At lambda = 0: B32/K1024 deviates +1.231 with 4.49%
  agreement, B16/K512 deviates less (+1.163) with 2.73%, and
  B32/K512 deviates most (+1.880) with 1.56%. Ranking these
  three by loss and ranking them by agreement give different
  orders.
- **In the entropy-collapsed cells (lambda = 0.135),
  agreement falls to 0.44-0.63%** (9-13 of 2048 positions)
  while held-out deviation remains in the same +1.6-1.8 band
  as far less extreme cells. A report of those cells by loss
  alone would call them comparable to B32/K512 lambda 0
  (+1.880, 1.56% agreement); by agreement they are three
  times further from the reference. This is the decoupling
  Andrei's protocol exists to catch, measured rather than
  asserted: at extreme concentration the loss number survives
  and the per-position behaviour does not.
- Chance agreement is 1/1024 = 0.098%; even the deepest cell
  (0.63%) is ~6x chance. Nothing here is described as
  "capability" in either direction — loss, agreement, and
  ratio are three separate measurements and are left as such.

## Verdict on the target (20+ ppb at <= +0.856)

**Not met.** No cell reaches 20+ params/byte at deviation
<= +0.856. The two closest approaches, one failing on each
axis:

- B16/K512 lambda 0.015: **16.70 ppb at +0.8625** — misses the
  deviation bar by 0.006 (the control is +0.8564).
- B16/K1024 lambda 0.015: **13.90 ppb at +0.8502** — meets the
  deviation bar, 6.1 ppb short of the ratio.
- At >= 20 ppb, the least deviation measured is **+1.388**
  (B32/K1024 lambda 0.045, 25.81 ppb) — 0.53 over the bar.

What was proven instead:

1. **Joint rate-distortion optimisation beats
   cluster-then-compress at every geometry tested.** At
   lambda = 0.005, ECVQ dominates plain Lloyd on bytes,
   held-out deviation, *and* teacher-forced agreement
   simultaneously, 4 geometries out of 4. Post-hoc Huffman on
   a plain-Lloyd clustering (the campaign's method) leaves
   all three on the table.
2. **The frontier bent, substantially, in the mid-range.**
   The deviation at ~17 ppb fell from ~+1.23-1.49 (plain) to
   +0.863; at ~26 ppb from +1.983 to +1.388; at ~35-48 ppb
   from +2.479 to ~+1.53. The sub-+0.87 region extended from
   11.01 to 16.70 ppb.
3. **The remaining gap to the target is structural, not
   entropic.** At the control geometry, even driving index
   entropy toward ~5 bits would leave the codebook + tables +
   header at ~14.5 KB of the ~49.8 KB budget for 20 ppb —
   reachable arithmetic only if usage concentrates far harder
   than lambda = 0.015, at which point deviation (B16/K512
   lambda 0.045: +1.534) and agreement (1.17%) have already
   left the bar behind. Within this model and dictionary
   family, 20 ppb at +0.856 would need the codebook itself
   attacked (smaller B at K512 gets closest: B16/K512
   lambda 0.015 missed by 0.006) or a better base model —
   the campaign's third lever, still untested.
4. **Records, kept separate as instructed:** 35.85 ppb
   remains the plain-Lloyd experimental maximum; 11.01 ppb
   at +0.856 was the research-budget point. This run adds an
   ECVQ frontier whose budget point is **13.90 ppb at
   +0.850** (B16/K1024 lambda 0.015, TF agreement 4.83%) and
   whose deepest point is 68.39 ppb at +1.836 with TF
   agreement 0.63% — the agreement figure travels with the
   ratio, per the discipline.

## Files

- `tools/vqec.cor` — the ECVQ tool (EC-Lloyd + campaign
  accounting + built-in tforce).
- `control.log` — the vqdeep control run in this tree.
- `sweep-*.log`, `validate*.log` — the sweep/validation cells.
- `REPORT-CAMPAIGN.md` — the deep-campaign report (reference).
- `REPORT.md` — this file. Nothing pushed; `~/workspace/cordon`
  untouched.
