# E-R10 — Pandora 100K Ladder, Rung 10, Track A (Preservation)

**Verdict: KILL on capability.** Post-hoc SVD generation of the trained
s90163 model's `w1` family, with a hard-budgeted sparse-correction pass,
fails the pre-registered capability bar at the rung-10 budget by a wide
margin, and the correction-budget curve — this experiment's named
product — shows the failure is structural, not a matter of a few more
correction bytes. Rung 10 does not live on Track A. Per the ladder's
rules, rung 10 moves to Track B (born-generated) form; this result does
NOT authorise a bigger correction budget.

Experiment run 2026-12-31, branch `density/ladder-r10`. Run directory:
`/root/cordon-diagnosis/runs/er10/` (recovery record
`RECOVERY-ER10.md`). All artefacts are Ratchet Guardian CANDIDATES;
nothing is promoted by this document.

## 1. The numbers that forced the verdict

Pre-registered rule: ADVANCE iff an artefact ≤ 432,537 B
(⌊4,325,376 / 10⌋, floor division per the 2026-12-31 01:41 spec
refinements) holds held-out NLL Δ ≤ +0.10 vs the FP32 master with the
strict battery intact (no drop from the master's 1/50).

Best in-budget candidate (w1, rank-32 int8 factors + the maximum
corrections the budget admits, K = 7,575):

| measure | master FP32 (same run) | best in-budget candidate | bar |
|---|---|---|---|
| total stored bytes | — | 432,536 (≤ 432,537 ✓) | ≤ 432,537 |
| logical params/byte | — | 10.0000 | ≥ 10 |
| held-out NLL | 3.3222787414670156 | 5.8664069487799715 | Δ ≤ +0.10 |
| NLL Δ | — | **+2.544** | ≤ +0.10 |
| strict battery (neural) | 1/50 | **0/50** | intact (1/50) |
| output agreement (teacher top-1, 2,048 held-out positions) | — | 6.15% | reported |

Both capability criteria fail, independently: the NLL gap is ~25× the
allowed delta, and the battery's single mastered item is lost in every
reconstructed candidate. Under refinement (4) this is recorded as
**KILL on capability** — not a cost hold: the candidate also matches
the master on inference cost (below), so no resource excuse applies.

## 2. Method (as frozen before measurement)

- Master: Cordon One s90163 FP32, sha256
  `6cbe9fc77761bfa2002a0d80649eb5395a6734fc6af6ab2dbecca6569384fe38`
  (== the served snapshot's hash; the master file itself untouched —
  all work on copies).
- Target family `w1` (6 × 512×1408 = 4,325,376 logical params);
  control family `wo` (6 × 512×512 = 1,572,864; budget
  ⌊1,572,864/10⌋ = 157,286 B).
- Generation: per-matrix truncated SVD via Gram + Jacobi (the
  Generation engine's `genfit`), factors stored as int8 group-512
  maxabs codes + f32 scales (GNS1 seed format). Ranks 32 and 64 for
  w1; 16 and 32 for wo.
- Corrections (CORR1, frozen for this experiment): global top-K
  entries across the family by |master − recon|, stored as
  {u32 family-flat index, f32 original value}, applied as exact SET.
  Selection is by residual magnitude only — no held-out data, no
  labels; the frozen evaluation sets were never touched.
- Artefact = GNS1 seed + CORR1 file + 64 B ER10M manifest. Every
  byte is counted: factors, scales, indices, values, headers,
  manifest. Hidden-dependency audit (refinement 2): the GNS1/CORR1
  formats and the expander are generic runtime; all learned content
  sits inside the counted files. No model-specific code, dictionary,
  seed or external state exists outside them.
- No artificial density (refinement 3): the generated weights ARE
  the forward weights of the evaluated model — each candidate was
  expanded to a full CINF checkpoint and judged by the standard
  harness (bc-train held-out probe, v1-eval strict battery,
  v1-sampler). Storage density is 10.0 p/B; resident density is the
  ordinary FP32 model's (78,772,468 B) and is reported as such —
  the two are never merged.
- Harness identical to the estate's V1 verify protocol; the same-run
  FP32 probe reproduced the recorded baseline exactly
  (3.3222787414670156), so all deltas are same-run deltas.

## 3. Budget ledger (every byte line)

GNS1 seed composition (header 128 B; per factor array: 8 B count +
8 B group count + 4 B × groups of scales + code bytes):

| candidate | factor codes | scales | array hdrs | seed hdr | GNS total |
|---|---|---|---|---|---|
| w1 r32 int8 | 368,640 | 2,880 | 192 | 128 | 371,840 |
| w1 r64 int8 | 737,280 | 5,760 | 192 | 128 | 743,360 |
| wo r16 int8 | 98,304 | 768 | 192 | 128 | 99,392 |
| wo r32 int8 | 196,608 | 1,536 | 192 | 128 | 198,464 |

CORR1 composition: 32 B header + 8 B/entry (4 B index + 4 B value).
Manifest ER10M: 64 B. Family totals:

| candidate | GNS | CORR | manifest | TOTAL | budget | p/B |
|---|---|---|---|---|---|---|
| w1 r32 K=0 | 371,840 | 32 | 64 | 371,936 | 432,537 | 11.629 |
| w1 r32 K=1,024 | 371,840 | 8,224 | 64 | 380,128 | 432,537 | 11.379 |
| w1 r32 K=2,048 | 371,840 | 16,416 | 64 | 388,320 | 432,537 | 11.139 |
| w1 r32 K=4,096 | 371,840 | 32,800 | 64 | 404,704 | 432,537 | 10.688 |
| w1 r32 K=6,144 | 371,840 | 49,184 | 64 | 421,088 | 432,537 | 10.272 |
| w1 r32 K=7,575 (max fit) | 371,840 | 60,632 | 64 | **432,536** | 432,537 | **10.000** |
| w1 r64 K=0 (over budget) | 743,360 | 32 | 64 | 743,456 | 432,537 | 5.818 |
| wo r16 K=0 | 99,392 | 32 | 64 | 99,488 | 157,286 | 15.810 |
| wo r16 K=3,600 | 99,392 | 28,832 | 64 | 128,288 | 157,286 | 12.260 |
| wo r16 K=7,224 (max fit) | 99,392 | 57,824 | 64 | **157,280** | 157,286 | **10.000** |
| wo r32 K=0 (over budget) | 198,464 | 32 | 64 | 198,560 | 157,286 | 7.921 |

Reconstruction fit quality (RMSE of generated family vs master):
w1 r32 0.047983, w1 r64 0.043279, wo r16 0.034535, wo r32 0.030105.
Doubling the w1 rank buys only a 10% RMSE reduction — the residual
is a long diffuse tail, not a low-rank remainder: for w1 the largest
residual is 0.2502 and the 7,575th largest is still 0.1511; for wo,
0.2076 and 0.1030 at K=7,224. There is no sparse spike structure for
a correction channel to exploit.

## 4. The correction-budget curve (the named product)

w1, rank-32 int8 generation; FP32 reference NLL 3.32228:

| correction entries K | correction bytes | total bytes | NLL | NLL Δ | battery | agreement |
|---|---|---|---|---|---|---|
| 0 | 32 | 371,936 | 5.95232 | +2.630 | 0/50 | 5.71% |
| 1,024 | 8,224 | 380,128 | 5.93323 | +2.611 | — | — |
| 2,048 | 16,416 | 388,320 | 5.91774 | +2.595 | — | — |
| 4,096 | 32,800 | 404,704 | 5.90341 | +2.581 | 0/50 | — |
| 6,144 | 49,184 | 421,088 | 5.88188 | +2.560 | — | — |
| 7,575 (budget max) | 60,632 | 432,536 | 5.86641 | +2.544 | 0/50 | 6.15% |

The entire correction budget — 60,632 B, 7,575 exactly-restored
weights, 0.175% of the family — buys **0.086 nats**. Marginal value
per entry decays from 1.9e-5 nats (first 1,024) to 1.1e-5 (last
1,431). Closing the remaining 2.444 nats to the bar at the tail rate
would need ≳ 220,000 entries ≈ 1.76 MB of corrections alone — over
4× the whole rung budget — with the rate still decaying. Corrections
are a garnish (≤ 0.09 nats at 14% of budget), never the meal.

Control family wo, rank-16 (a capture-favourable family):

| K | total bytes | NLL | NLL Δ | battery | agreement |
|---|---|---|---|---|---|
| 0 | 99,488 | 5.06937 | +1.747 | — | — |
| 3,600 | 128,288 | 4.90751 | +1.585 | — | — |
| 7,224 (budget max) | 157,280 | 4.77869 | +1.456 | 0/50 | 28.08% |

Over-budget evidence points (capability reported, rung not claimed):
w1 r64 K=0 at 743,456 B (1.72× budget): NLL 4.30240, Δ +0.980,
battery 0/50. wo r32 K=0 at 198,560 B (1.26× budget): NLL 4.42548,
Δ +1.103. Even spending 72% over budget on rank alone leaves the
model ~10× outside the NLL bar — the gap is not a rank shortage at
these ranks and not a correction shortage; it is the mechanism.

Latency and memory (broadened Guardian set): offline fit ≈ 3–4 min
per matrix family under shared load; CORR1 application via the
Cordon expander 0.60 s at 134,484 KB peak RSS; inference on every
reconstructed candidate ≈ the master's own cost (probe peak RSS
≈ 394.5 MB vs FP32 394,332 KB; battery peak RSS ≈ 346.5 MB vs
346,568 KB) — matched compute, as expected: once expanded, the
artefact is the same architecture. The failure is purely capability.

## 5. Unedited samples

FP32 master (v1-sampler, neural mode):

- "Hello, how are you today?" → `55`
- "What is the capital of France?" → `40`
- "Write a one-sentence summary of why the sky is blue." →
  `A: Hi, the ladies the next day day. / B: Oh, that's a bookill.
  Askipped the corner calls the corner took the corner took the
  corner too. …`

w1 r32 K=0 (371,936 B):

- "Hello, how are you today?" → `474`
- "What is the capital of France?" → `54`
- sky prompt → `--14-1--17(-1ed 86-7---6-6-66-7-67,s0,,,,…`
  (digit/punctuation noise)

w1 r32 K=7,575 (432,536 B, the rung artefact):

- "Hello, how are you today?" → `474`
- "What is the capital of France?" → `485`
- neural-think on prompt 1 →
  `41767 / 46166666666666666666244666000004-4444444444444444460000 …`

Maximum corrections change the digits; they do not restore even the
master's (already weak) exact short answers, let alone coherence.
Full raw sampler output: run dir `logs/samples-*.txt`.

## 6. What this means for rungs 100 and 500

**Track A (post-hoc generation of a conventionally trained model):**
dead at rung 10, and higher rungs are strictly harder. Rung 100
allows 43,253 B for this family — an int8 rank-8 factorisation
(~92 KB of codes alone) already breaches it 2×, and rung 10's
mechanism fails capability by 25× the NLL bar at 10× that budget.
The 2026-12-27 precedent (post-hoc generation scoring below uniform
random) and this measurement agree: a conventionally trained
Cordon One does not contain a compact generated form that post-hoc
fitting can extract. No correction budget at any plausible size
changes this — §4's curve is the proof.

**Track B (born-generated):** rung 10's honest home. The only
positive precedents in the estate (Pandora v3/v11 tiers) are models
trained in generated form from step 0, and the architecture phase's
C1 result shows a factorised structure installed by training can be
learned — though C1 also warns that factorisation ≠ behaviour
transfer. A Track B rung-10 attempt must therefore (a) train with
the factorised/generated form inside the training loop, (b) be
judged by this same evidence set at matched storage AND matched
compute, and (c) treat the correction channel as measured here:
a ≤ 0.09-nat garnish, never a rescue mechanism. Rungs 100 (43,253 B)
and 500 (8,650 B) are Track B training-form questions; nothing in
this experiment licenses extrapolating v3/v11's tiny-model results
to them — each rung still advances only when its own capability
survives measurement.

Scope note: this experiment replaced one family at a time with the
rest of the model intact. Whole-model post-hoc generation would
compound per-family errors and can only be worse.

## 7. Artefacts and reproduction

- Cordon expander: `tools/density/ladder_r10.cor` (this branch) —
  applies CORR1 to a GNS1-reconstructed checkpoint. Verified: its
  output for the K=7,575 candidate is byte-identical to the C
  reference tool's corrected checkpoint (sha256
  `1f333083050a2f76b44480c172d044f9256f675ca1d5ed379f965b110cf17eea`
  both ways).
- Fit/account tooling (offline, run-dir only, not landed):
  `genfit` (Generation engine), `corrtool`, `agree` (teacher top-1),
  drivers and full logs under `/root/cordon-diagnosis/runs/er10/`
  (`probes.txt`, `scores.txt`, `agreements.txt`, `fits/`,
  `logs/`). The offline fit tools are C research tooling in the run
  directory, deliberately not landed in the repository tree; the
  artefact formats (GNS1, CORR1, ER10M) and the expander are the
  landed, Cordon-native surface.
- Guardian disposition: all 11 candidates are CANDIDATES; the
  rung-10 artefact (w1 r32 K=7,575) is recorded as a REJECTED
  candidate with this document as its evidence. FP32 master, served
  artefact, lineage and live preview untouched throughout.
