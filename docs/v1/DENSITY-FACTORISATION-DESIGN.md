# Density Engine 3 — FACTORISATION: design + pre-registration

_Programme: DENSITY-ENGINES-PROGRAMME.md §6. Branch `density/factorisation`.
Status: EXPERIMENTAL. Every artefact this engine produces is a CANDIDATE for
the Ratchet Guardian; nothing here is accepted, served, or promoted.
Claim type: (b) CAPABILITY-PRESERVING only — factorisation is lossy in weight
space by construction; the claim, if any, is about measured behaviour._

This document is the pre-registration. It is committed BEFORE any spectrum
is measured and before any battery run on a factorised artefact. Error
budgets, rank points, and the rank-selection rule below are fixed by this
commit; they are not tuned after results arrive.

## Subject

The real Cordon One checkpoint s90163 (19,692,080 params, FP32 weights
78,772,468 B in CINF; sha256(model.cinf) =
6cbe9fc77761bfa2002a0d80649eb5395a6734fc6af6ab2dbecca6569384fe38).
Architecture: L6 / D512 / H8 / MLP 1408 / V768 (tied head) / W128.
Hybrid layers: even layers are Gated Delta-Rule, odd layers Sliding-Window
attention (inf_layer_kind(l) = l % 2).

CINF weight-stream layout (verified against inf/inf_ckpt.cor and
inf/inf_core.cor; parameter count recomputed from the layout =
19,692,080, exact):

- wte: 768x512 (tied embedding/head)
- per layer: rms_mix[512]; wq, wk, wv, wo [512x512]; kind-0 layers only:
  w_decay[512x8], b_decay[8], w_beta[512x8], b_beta[8]; rms_ffn[512];
  w1[512x1408]; w3[512x1408]; w2[1408x512]
- rms_final[512]

## Matrix classes (registered in advance)

| Class | Matrices | Shape | Count | Elements |
|---|---|---|---|---|
| ATTN | wq, wk, wv, wo per layer | 512x512 | 24 | 6,291,456 |
| MLP | w1, w3 per layer | 512x1408 | 12 | 8,650,752 |
| MLP | w2 per layer | 1408x512 | 6 | 4,325,376 |
| EMB | wte (tied) | 768x512 | 1 | 393,216 |
| SMALL | rms_mix, rms_ffn, rms_final, w_decay, b_decay, w_beta, b_beta | vectors / 512x8 | — | 301,664 |

Factorisable share (ATTN+MLP): 19,267,584 of 19,692,080 params (97.84%).

- SMALL is never factorised: the tensors are vectors or 512x8 gates; a
  low-rank form cannot beat raw storage and the class is 1.5% of params.
  Stored raw, counted in every artefact.
- EMB is EXCLUDED from the whole-model curve points, with the reason stated
  here in advance: wte is the tied embedding/head — the same matrix is read
  at input and at output, so its approximation error is paid twice, and at
  768x512 a rank-r factorisation saves only above r < 307 while the class is
  2.0% of params. EMB spectra ARE measured and reported (per-matrix
  findings); if the measured spectrum shows EMB inside the ATTN budget at a
  rank that saves bytes, that is reported as a finding, not silently folded
  into a curve point.

## Transform

Per matrix W (m x n, row-major as stored): full SVD via the Gram matrix
W^T W (min-dimension side) + Jacobi eigendecomposition; rank-r truncation
W_r = U_r diag(s_r) V_r^T. Factors stored as A = U_r diag(sqrt(s_r)) and
B = diag(sqrt(s_r)) V_r^T (balanced split), each m x r and r x n FP32
values in this engine. Factorisation error is measured exactly from the
singular spectrum: relFrob(r) = sqrt(1 - sum_{i<=r} s_i^2 / sum_i s_i^2),
and the spectral residual s_{r+1} / s_1.

## Error budgets (registered in advance, per class)

- ATTN: relative Frobenius <= 0.10 at the selected rank.
- MLP: relative Frobenius <= 0.10 at the selected rank.
- These are weight-space budgets. The spec is explicit that weight-space
  budgets may not predict capability; the battery + held-out loss lines are
  the capability evidence, reported beside every density number.

## Rank points (whole-model curve, registered in advance)

Uniform rank fraction of min(m, n) applied to ATTN+MLP (EMB raw, SMALL raw):

- F1: fraction 1/2 — ATTN r=256, MLP r=256
- F2: fraction 1/4 — ATTN r=128, MLP r=128
- F3: fraction 1/8 — ATTN r=64, MLP r=64

Plus the registered operating point:

- F-BUDGET: per class, the coarsest rank inside that class's error budget
  (one rank per class, chosen from the measured spectra by the rule, not
  per matrix and not after seeing battery results).

## Artefact format (.cfac v1)

Binary container, all integers little-endian:

- header: magic "CFAC", u32 version=1, u32 np (unique params), u32 nseg
- per segment: u8 kind (0=raw f32 block, 1=factorised matrix),
  u32 stream_offset (in f32 elements, into the CINF weight stream),
  for kind 0: u32 n (element count), then n f32 values;
  for kind 1: u32 m, u32 n, u32 r, then A (m*r f32), then B (r*n f32)
- trailer: sha256 of the source model.cinf (32 bytes) + u32 segment count
  check

Stored bytes = the .cfac file size, in full. Expansion (factors multiplied
out, segments spliced into a copy of the source CINF header/merges, FNV-1a
checksum recomputed) yields a round-trip CINF that the stock harness loads
unmodified. The expander is implemented in Cordon and landed with this
engine (tools/density/factorisation/); the SVD analysis tooling lives in
the run dir (scratch), per the programme's tooling rule.

## Counting (programme §2, binding)

- Unique learned parameters: 19,692,080 (all points).
- Stored parameters: parameters physically present as values in the .cfac
  (factor entries + raw segments), reported per point.
- Stored density = 19,692,080 / .cfac file bytes.
- Factors are FP32 in this engine. Composition with quantisation
  (factorise, then quantise the factors) is estimated in the results doc,
  not built (pipeline order §3; the composition itself is gate G-D4).

## Evaluation (same harness as the quantisation programme)

- Strict battery: /root/qa-eval-s90163/build/v1-eval, neural-only line.
  Baselines of record (same harness, same checkpoint): FP32 neural 1/50;
  INT8 served artefact battery delta 0.
- Held-out loss: /root/borncomp/build/bc-train probe f32. Baseline of
  record: FP32 held-out NLL per chunk 3.3222787414670156. Loss delta is
  reported against FP32 and judged against the Guardian tolerance
  (programme §8: battery non-inferior AND loss delta <= +0.05).
- Unedited samples: v1-sampler output per point, quoted in the results doc.
- The battery is coarse (1/50 baseline) and cannot certify fine-grained
  quality; the loss delta is the sensitive instrument. Both are printed.

## Non-goals

- No recovery fine-tuning of factorised artefacts (programme §6).
- No per-matrix rank cherry-picking after battery results; ranks follow
  the registered points and the registered selection rule only.
- No serving, promotion, or lineage change. Candidates only.
