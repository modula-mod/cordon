# Density Engine 3 — FACTORISATION: results

_Programme: DENSITY-ENGINES-PROGRAMME.md §6, gate G-D3. Branch
`density/factorisation`. Design + pre-registration:
`docs/v1/DENSITY-FACTORISATION-DESIGN.md` (committed before any
measurement). Status: EXPERIMENTAL. Every artefact below is a CANDIDATE
for the Ratchet Guardian; nothing is accepted, served, or promoted by
this document. Claim type: (b) CAPABILITY-PRESERVING — judged, and in
almost every case refused, on the evidence in the table._

Subject: the real Cordon One checkpoint s90163 (19,692,080 params;
sha256(model.cinf) =
6cbe9fc77761bfa2002a0d80649eb5395a6734fc6af6ab2dbecca6569384fe38).
Method: exact singular spectra per weight matrix (Gram + Jacobi
eigendecomposition, f64), balanced low-rank factors (FP32), .cfac v1
artefacts, round-trip CINFs evaluated on the stock harness — the same
battery, probe, and sampler, with the same freeze format, as the
quantisation programme. My own FP32 baseline run reproduced the recorded
baselines exactly (battery neural 1/50; held-out NLL 3.3222787414670156,
bit-identical), so the rows below are comparable line-for-line.

## The curve (density is never printed without capability beside it)

| Point | Ranks (ATTN/MLP) | Stored bytes (.cfac) | Params/byte | Stored values | Worst per-matrix relFrob (actual) | Battery, neural (50) | Held-out NLL | ΔNLL vs FP32 |
|---|---|---|---|---|---|---|---|---|---|
| FP32 (parent) | — | 78,772,468 (CINF) | 0.2500 | 19,692,080 | 0 | **1/50** | 3.322279 | — |
| INT8 (served, reference) | — | 20,616,001 | 0.955 | 19,692,080 | — | 1/50 (delta 0) | 3.321911 | −0.000368 |
| F1 | 256 / 256 | 62,254,131 | 0.3163 | 15,563,312 | 0.4432 | 0/50 | 3.462635 | **+0.140356** |
| F2 | 128 / 128 | 31,976,499 | 0.6158 | 7,993,904 | 0.6662 | 0/50 | 5.003679 | **+1.681401** |
| F3 | 64 / 64 | 16,837,683 | 1.1695 | 4,209,200 | 0.8071 | 0/50 | 6.614700 | **+3.292421** |
| F-BUDGET | 388 / 480 | 106,196,019 | 0.1854 | 26,548,784 | 0.0996 | **1/50** | 3.325954 | **+0.003675** |

Full battery lines: FP32 neural 1/50, think 1/50, assisted 9/50,
workspace 18/50. F1/F2/F3: neural 0/50, think 0/50, assisted 8/50,
workspace 18/50. F-BUDGET: neural 1/50, think 2/50, assisted 9/50,
workspace 18/50 (the single neural hit lands in a different answer
category than FP32's; the headline is non-inferior, the loss line is the
sensitive instrument).

## Verdict

**Factorisation finds no capability-preserving operating point at any
density above the FP32 parent — and none above the INT8 artefact the
Guardian has already accepted.**

- The only point that preserves measured capability is F-BUDGET
  (ΔNLL +0.0037, inside the Guardian's +0.05 tolerance; battery
  non-inferior) — and it is an *expansion*: 106,196,019 stored bytes,
  0.1854 params/byte, worse than storing the FP32 weights outright.
  At the pre-registered weight-error budget (relative Frobenius ≤ 0.10
  per class), this model's matrices need ranks of 388 (ATTN) and 480
  (MLP) out of 512, where two factor matrices hold more values than the
  matrix they replace.
- Every point that actually compresses fails capability, monotonically:
  F1 (0.3163 p/B) already breaches the loss tolerance at +0.1404 and
  loses the battery's single point; F2 and F3 are progressively
  destroyed (+1.68, +3.29 NLL; battery 0/50; F2/F3 sampler and battery
  generations degenerate into repeated-token loops).
- Judged against the last accepted artefact (INT8, 0.955 p/B, battery
  1/50, ΔNLL −0.0004), every candidate is dominated: F1 and F2 are less
  dense *and* capability-failing; F3 is denser (1.1695) and fails on
  both Guardian terms; F-BUDGET preserves capability at a density the
  ratchet has already passed. **Recommendation to the Guardian: reject
  all four candidates; the ratchet does not move.**

## Per-matrix findings (spectra measured, not assumed)

Full per-matrix table: `tools/density/factorisation/spectra-s90163.csv`
(43 matrices: relFrob on a 12-rank grid, energy ranks, budget ranks).

- **The trained matrices are spectrally flat.** Budget rank (coarsest r
  with relFrob ≤ 0.10): ATTN 304–388 (median 378.5 of 512); MLP 446–480
  (median 477). Capturing even 90% of Frobenius energy takes median
  rank 229 (ATTN) and 328 (MLP). There is no low-rank structure at
  FP32-factor storage for this engine to exploit; training used the
  full rank.
- **MLP refuses hardest.** w1/w3 are the least factorisable matrices in
  the model (budget ranks 478–480, median relFrob at r=128: 0.654);
  w2 is marginally softer (median budget 465.5). The class that holds
  65.8% of the model's parameters is the class that compresses least.
- **ATTN is uneven.** wq/wk are the stiffest (median budget 383/382);
  wo is the softest attention matrix (median 330) and softens with
  depth — L0.wo budget 369, L4.wo 304, L5.wo 315. If a future variant
  of this engine factorises anything selectively, wo in the deep layers
  is where the spectrum offers the most — noted as a finding; the
  pre-registered rule (one rank per class, no per-matrix picking) was
  not bent to chase it.
- **EMB (wte, tied) is a spike on a fat tail.** σ1 = 44.62 of ‖W‖F =
  49.84; 90% of energy sits in 4 ranks — and the remaining 10% is
  spread so evenly that relFrob is still 0.1128 at r=256 and the budget
  rank is 281, where factor storage (359,680 values) barely beats the
  matrix itself (393,216). The pre-registered exclusion of EMB from the
  curve points is confirmed by measurement: factorising it inside
  budget saves ~8.5% of its values while paying its error twice (input
  embedding and tied output head).

## Method verification

- Predicted (from spectra) vs actual (reconstructed from stored f32
  factors) worst-case relFrob agreed to 6 decimal places at all four
  points (0.443247, 0.666202, 0.807069, 0.099623) — the SVD pipeline
  measures what it claims.
- The .cfac format is proven complete in Cordon: the landed expander
  (`tools/density/factorisation/factor_expand.cor`) expanded
  model-F2.cfac against the parent CINF and produced a round-trip CINF
  **byte-identical** to the analysis tool's, with the parent sha256
  binding verified inside the expander.
- Artefact accounting is the .cfac file size in full: header, per-segment
  headers, factor payloads, raw segments, and the sha256 trailer are all
  counted. Segment count per artefact: 55 (42 factorised matrices + 13
  raw spans).

## Counting (programme §2)

| Point | Unique learned | Stored values | Stored density | Resident (expanded) | Generated |
|---|---|---|---|---|---|
| F1 | 19,692,080 | 15,563,312 | 0.3163 | 19,692,080 in 78,772,468 B (0.2500) | 0 |
| F2 | 19,692,080 | 7,993,904 | 0.6158 | same | 0 |
| F3 | 19,692,080 | 4,209,200 | 1.1695 | same | 0 |
| F-BUDGET | 19,692,080 | 26,548,784 | 0.1854 | same | 0 |

Factorisation here is a storage format: expansion materialises the full
model, so resident density is FP32's at every point. No parameter is
generated or paged by this engine, and no number above is a generation
or resident number dressed as storage.

## Composition with quantisation (estimate only — not built)

Pipeline order §3 puts quantisation after factorisation. Estimating
factors→INT8 at 1 byte/value (group-scale overhead <1% at group 512,
from the quantisation programme's measured int8 accounting), raw
segments kept FP32, entropy coding ignored (conservative):

| Point | Estimated stored bytes | Estimated params/byte | ΔNLL before factor quantisation |
|---|---|---|---|
| F1 → INT8 factors | ≈16,836,800 | ≈1.170 | +0.1404 (already failing) |
| F2 → INT8 factors | ≈9,267,392 | ≈2.125 | +1.6814 (destroyed) |
| F3 → INT8 factors | ≈5,482,688 | ≈3.592 | +3.2924 (destroyed) |
| F-BUDGET → INT8 factors | ≈27,822,272 | ≈0.708 | +0.0037 (preserving, before added quantisation error) |

The composition is arithmetically real and practically empty: the only
capability-preserving composition (F-BUDGET → INT8 factors, ≈0.708
p/B) still loses to the already-accepted plain INT8 artefact (0.955
p/B) before its own added quantisation error is even counted, and every
denser composition inherits a capability failure from the factorisation
stage. For comparison, the quantisation programme's own curve on this
checkpoint reaches 1.0764 p/B at ΔNLL +0.0009 (int8g512) — and its
sub-8-bit points fail capability on this model too (int4clip ≈6.44
NLL). On s90163 as trained, structure-side compression has nothing to
add to width-side compression; if the estate wants more density at
preserved capability, the evidence of both programmes points away from
post-hoc weight transforms and toward training-time structure (the
born-compressed direction), which is a separate decision.

## Samples (unedited; full logs in the run dir)

FP32 — "What is the capital of France?" → `40`; F1 — same prompt →
`50`; F-BUDGET — same prompt → `40`, and prompt 1 identical to FP32
(`55`). F2/F3 generations degenerate (repeated-token runs to the
generation cap, visible in the battery logs). Full sampler outputs:
`/root/cordon-diagnosis/runs/density-factorisation/logs/samples-*.txt`.

## Limits of this result

- The battery's resolution is coarse (1/50 baseline): it can refuse
  F1–F3 (with the loss line's agreement) but it cannot certify
  F-BUDGET's quality beyond non-inferiority on 50 items; the ΔNLL
  +0.0037 is the stronger evidence there.
- Factors are FP32 by design in this engine; the composition figures
  above are estimates, not measurements, and are labelled as such.
- No recovery fine-tuning was performed or is implied (programme §6
  non-goal): whether training could buy back F1-class errors is a
  different programme's question, and it would change what "the model's
  parameters" are.

## Artefacts

Run dir `/root/cordon-diagnosis/runs/density-factorisation/`:
`variants/model-{F1,F2,F3,FB}.cfac` + round-trip `.cinf` files,
`spectra.csv`, `logs/` (battery/probe/sampler per point), `factool.c`
(scratch analysis tooling — not landed, per the programme's tooling
rule). Landed in-repo: this doc, the design doc, the Cordon expander,
and the spectra table. All artefacts are CANDIDATEs. The served
artefact, Seal snapshots, and canonical lineage were never touched.
