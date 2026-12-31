# E-R100 — Rung 100, Both Tracks (Pandora 100K Ladder, spec §8.2)

Branch `density/ladder-r100`. Run dir `/root/cordon-diagnosis/runs/ladder-r100/`.
Recovery record `/root/cordon-diagnosis/runs/RECOVERY-LADDER-R100-R500.md`.
All artefacts are experiment copies and Guardian CANDIDATES. Nothing here
promotes; the FP32 master, served artefact, Seal snapshots and lineage
were never written (§9).

## Track B arm — the precedent test (born-generated, v11 recipe)

### Config identification
The v11 artefacts were deleted after their run; only `docs/PANDORA-V11.md`
and checksums survive. The 100 ppb configuration was reverse-engineered
from the `pv11_logical_params` / `pv11_accounted_bytes` formulae in
`pandora/pandora_v11.cor` and is **uniquely identified**: it matches three
independent recorded byte counts (full 132,460 B; uniform-rank ablation
130,156 B; no-specialist ablation 111,308 B) and the recorded logical
count. Config: L=4, D=256, H=4, MLP=512, r_emb=24, r_tt_max=4, E=8,
K_top=2, r_spec=2, r_router=12, ra_init=3, rt_init=3, K_patch=256,
adaptive on.

### Reproduction (600 steps, current toolchain)
Proof suite first: **all 10 Pandora v11 proofs PASS**, with metrics
identical to the record (forward parity 4.17e-07, backward parity
7.54e-05, roundtrip 29,484 B, patch proof 28,972 B).

| Measure | v11 record (600 steps) | E-R100 repro (600 steps) |
|---|---:|---:|
| Artefact bytes | 132,460 | **132,460** |
| Logical params | 13,711,632 (13.71M) | **13,711,632** |
| Logical params/byte | 103.5 | **103.52** |
| Final ranks ra / rt | [5,4,1,2] / [4,4,1,3] | **[5,4,1,2] / [4,4,1,3]** |
| Held-out NLL | 3.3638 | **3.3638** |
| Unseen-answer NLL | 1.9521 | **1.9521** |
| Seen /80 | 23 | **23** |
| Unseen /80 | 18 (0/9/9/0) | **18 (0/9/9/0)** |
| Decode tok/s | 1,992 | 2,327 (faster host) |
| Peak RSS | 7.49 MB | 8.03 MB |
| Gate 0 overlap / Gate 1 tamper | 0 / rejected | **0 / REJECTED** |

The reproduction is exact on every capability figure. Stored-program
parameter count (§3.3): 65,168 f16 values; active params per eval
4,274,448; the logical count describes generated field size, and the
stored count is the information budget — both are reported, never merged.

Unedited sample behaviour is the eval harness's own: the artefact is a
byte-level research model; its generations are those of the v11 line
(prose-like byte continuations and exact-format probe answers, scored
above — the /80 lines ARE the unedited answers, marked by the harness).

### x10 training budget (6,000 steps, same config, same corpus)
Two independent runs produced a **bit-identical artefact** (sha256
93d1b11cac098092add3c80350c122de5e97dc1ba2a5b04c0fafac903d02770c) —
training is deterministic under the fixed seeds.

| Measure | 600 steps | 6,000 steps (x10) |
|---|---:|---:|
| Artefact bytes | 132,460 | 130,924 |
| Logical params/byte | 103.52 | 104.73 |
| Final ranks ra / rt | [5,4,1,2] / [4,4,1,3] | [5,2,2,3] / [4,3,2,3] |
| Train loss (final) | 1.7945 | 0.3533 |
| Held-out NLL | 3.3638 | 3.2358 |
| Unseen-answer NLL | 1.9521 | **2.3832 (worse, +0.431)** |
| Seen /80 | 23 | 34 |
| **Unseen /80** | **18 (0/9/9/0)** | **17 (0/9/8/0)** |
| Decode tok/s / peak RSS | 2,327 / 8.03 MB | 2,276 / 8.01 MB |
| Train CPU-h | 0.0105 | 0.1055 |

### Track B verdict — KILL (pre-registered §8.2 rule)
"x10 training budget buys no capability over the reproduced v11 line."
Unseen exact-match went **18/80 -> 17/80** and unseen-answer NLL degraded
by +0.43 nats, while seen accuracy rose 23 -> 34 and train loss fell
1.79 -> 0.35: the extra budget buys memorisation of the 240-probe train
split and prose fit, not generalisation. The ceiling at fixed density on
this corpus is in the mechanism-at-fixed-data, not the step count.
Rung 100 Track B is recorded KILL for the "more steps" direction;
reproduction itself is confirmed (the v11 line is real and repeatable).
Matei prediction #3 ("x10 buys only single-digit battery points"):
**confirmed** — the purchase was -1 unseen points.

## Track A arm — shared-basis generation of Cordon One's attention family

Family: wq/wk/wv/wo x 6 layers of s90163 = 24 x 512x512 = **6,291,456
logical params**. Budget (floor division): **<= 62,914 B** total.
Method: per class, shared right basis V (512 x r) from the stacked Gram
sum_l W^T W (Jacobi), per-layer coefficients W_l * V; basis + coefficients
int8 group-512 maxabs (GNS1 files, scales counted); sparse corrections =
global top-K across the family by |master - recon| (ATT4, 8 B/entry, SET
semantics); + 64 B ER100M manifest. Artefact totals at the max points:
**62,912 B = 100.0041 logical params/byte**.

Fit quality: per-class reconstruction RMSE 0.041-0.057, nearly rank-flat
(wq 0.0516 @ r2 -> 0.0512 @ r4) — the shared basis at rung-100 ranks
captures a few percent of the family. Residual tail at r3/K=2,314: the
2,314th-largest |error| is still 0.195 (max 0.317).

### Correction-budget curve (the arm's named product)
Held-out NLL (bc-train probe; same-run FP32 = 3.3222787414670156,
reproduces the recorded baseline exactly). Total artefact fixed at
62,912 B on each max point; K=0 points are basis-only (under budget).

| Point | Basis bytes | Corr bytes | K | Total B | NLL | Delta vs FP32 |
|---|---:|---:|---:|---:|---:|---:|
| r2 c0 | 29,856 | 32 | 0 | 29,952 | 5.7563 | +2.4340 |
| r2 c4120 | 29,856 | 32,992 | 4,120 | 62,912 | 5.7503 | +2.4280 |
| r3 c0 | 44,304 | 32 | 0 | 44,400 | 5.7575 | +2.4352 |
| r3 c800 | 44,304 | 6,432 | 800 | 50,800 | 5.7549 | +2.4326 |
| r3 c1600 | 44,304 | 12,832 | 1,600 | 57,200 | 5.7488 | +2.4266 |
| r3 c2314 | 44,304 | 18,544 | 2,314 | 62,912 | 5.7456 | +2.4233 |
| r4 c0 | 58,752 | 32 | 0 | 58,848 | 5.7021 | +2.3798 |
| r4 c508 | 58,752 | 4,096 | 508 | 62,912 | 5.6989 | +2.3766 |

Reading: the full correction budget buys **0.003-0.012 nats** depending on
rank (~0.0005 nats per correction KB, falling). Rank buys slightly more
(r2->r4 at K=0: 0.055 nats for +28,896 basis bytes) but the family is
~2.4 nats from the master on every in-budget point. Closing the gap at
the measured tail rate needs ~4 MB of corrections — ~64x the entire
rung budget. Strict battery: r3 c0 neural **0/50**, think 0/50, assisted
8/50 (same-run FP32: 1/50, 1/50, 9/50) — the mastered item is lost.
Strict battery at the basis-only and all max points: neural **0/50**,
think 0/50, assisted 8/50 — uniform across r2 c4120, r3 c0, r3 c2314,
r4 c508 (same-run FP32: 1/50, 1/50, 9/50). Teacher top-1 agreement with
the FP32 master over the first 2,048 held-out tokens: r2 c4120
109/2048 = 5.32%, r3 c2314 133/2048 = 6.49%, r4 c508 123/2048 = 6.01%
— the same few-percent territory as E-R10's per-matrix SVD (6.15%).

Unedited samples (v1-sampler, neural mode, same harness):

- FP32 master: "Hello, how are you today?" -> `55`;
  "What is the capital of France?" -> `40`.
- r3 c2314 candidate: "Hello, how are you today?" -> a degenerate
  repetition loop (verbatim first lines: blank, `1 `, blank, `1 `,
  blank, `1 `, ...). The generated text is not degraded prose; the
  attention family's destruction collapses generation outright.

### Track A verdict — KILL on capability
Shared-basis post-hoc generation of a real trained model's attention
family at rung 100 preserves nothing (best in-budget delta +2.3766 vs
any plausible tolerance; battery 0/50). This converts the 2026-12-27
post-hoc failure from qualitative to a measured curve on the attention
classes: at 100 params/byte the shared basis itself is the failure —
corrections never get a chance to matter. Rung 100 on Track A is KILL
for shared-Gram-basis generation on this substrate.

## Counting summary (§3.2, both arms)

Track B (per artefact; stored params = f16 values in the .pad11 file):

| Artefact | Stored B | Stored params | Resident (peak RSS) | Logical params | Logical p/B | Stored p/B |
|---|---:|---:|---:|---:|---:|---:|
| repro 600 steps | 132,460 | 65,168 | 8.03 MB | 13,711,632 | 103.52 | 0.4920 |
| x10 6,000 steps | 130,924 | 64,404 | 8.01 MB | 13,711,632 | 104.73 | 0.4920 |

Track A (family artefact; the rest of the model is the master itself,
not part of the rung artefact — family-replacement accounting as in
E-R10):

| Point | Stored B (artefact) | Stored values (int8 codes + scales + corr entries) | Resident | Generated (family) params | Logical p/B |
|---|---:|---:|---:|---:|---:|
| r4 c508 (best) | 62,912 | 58,752 B factors + 508 corr entries | = master (probe RSS 394,460 KB) | 6,291,456 | 100.0041 |

Hidden-dependency audit (§3.6): the fit tools (genfit/corrtool4) and
the expander are generic — any checkpoint, any family; all learned
content (basis, coefficients, scales, corrections) is inside the
counted artefact files. No model-specific state lives outside them.
No artificial density (§3.7): every generated family weight
participates in the forward computation of the evaluated model;
comparisons are at matched storage (family budget) and matched compute
(identical architecture once expanded — probe/battery RSS match the
master's own).

Latency/memory: Track A probe wall ~45 s per candidate vs FP32 11 s
(same process shape; the probe harness re-reads per chunk — recorded
as measured, not normalised); battery peak RSS ~346.5 MB on all
points, matching FP32. Track B decode/RSS in the arm tables above.

## Cordon expander (landed tooling)
`tools/density/ladder_r100.cor` reconstructs the candidate checkpoint
from the counted artefacts alone (4 GNS1 seeds + ATT4 corrections +
master substrate) and recomputes the CINF checksum. Verified
byte-identical to the fit pipeline's output on both headline
candidates: r4 c508 sha256
6e9c4f50a9e60e771bffb5030e2fd4d5bf28794f994bf63bca0fbea32e3310a2,
r3 c2314 sha256
fff121a68279bc1718503ac16e9aa0db8617b0d4b9cfc5d9b5a6cc0ba07fd0cc.

## Guardian disposition
All Track A sweep artefacts and both Track B artefacts are Guardian
CANDIDATES. The rung-100 Track A headline candidate (r4 c508,
62,912 B, 100.0041 family p/B) is recorded as a **REJECTED** candidate
with this document as its evidence (capability KILL, above). Track B
rung 100 is recorded KILL for the extended-training direction with
the reproduction confirmed. Nothing is promoted; no artefact reaches
any user-facing surface (§9).

## Addendum (2026-12-31): Track B unedited samples

Greedy generations (r500 sampler, first unseen probes per family),
recorded after the main commit for completeness — the verdicts above
do not depend on them:

Reproduction (600 steps): samples in
`/root/cordon-diagnosis/runs/ladder-r100/samples-repro600.txt`.
x10 (6,000 steps):
`CALC 54+73= => 42 [expected 127]`; `CALC 75-45= => 35 [expected 30]`;
`CALC 10*3= => 12 [expected 30]`; `LOGIC (T OR T) AND NOT F= => T [T]`;
`LOGIC NOT (T OR T)= => T [expected F]`; `CMP 67>83? => T [expected F]`;
`CMP 94>60? => T [T]`; `COR let p=16; p=p+4; p=> => 10 [expected 20]`;
`COR let p=17; p=p-9; p=> => 1 [expected 8]`.
Same shape as the scores: format perfect, logic mostly right,
number answers plausible-shaped and wrong.
