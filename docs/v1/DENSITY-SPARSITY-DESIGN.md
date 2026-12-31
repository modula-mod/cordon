# Density Engine 4 — SPARSITY: design and pre-registration

_Programme: DENSITY-ENGINES-PROGRAMME.md §7. Gate: G-D3. Branch:
`density/sparsity`. Status: EXPERIMENTAL. Every artefact this engine
produces is a CANDIDATE for the Ratchet Guardian; this engine accepts
nothing itself. Claim type for every point: (b) capability-preserving
candidates, judged on measured behaviour, never on weights._

This document is committed BEFORE any sparsity measurement on the real
checkpoint. Structures, importance criteria, targets, storage format and
counting rules below are fixed in advance and will not be tuned after
seeing the battery.

## Subject

Cordon One s90163 — 19,692,080 params, FP32 weights 78,772,468 B
(model.cinf sha256 6cbe9fc7...fe38). Architecture: V768 L6 D512 H8
MLP1408 W128. Layers alternate kind: even layers are gated-delta
recurrent (kind 0, with w_decay/b_decay/w_beta/b_beta), odd layers are
RoPE attention (kind 1). Per layer: wq/wk/wv/wo [512x512]; w1/w3
[512x1408]; w2 [1408x512]; plus rms vectors and (kind 0) the decay set.
wte [768x512] is the tied embedding (input and output side).

## Structures (fixed in advance)

All structures are shape-preserving at reconstruction: pruned entries
are zero in the reconstructed model. The sparse artefact stores only
surviving values plus the pattern that says where they go. No
unstructured element-wise pruning is reported as density: every point
below has a pattern whose coded size is counted in stored bytes.

1. **CH — MLP channel pruning.** Remove whole intermediate channels:
   column m of w1 and w3, row m of w2, in every layer. Importance,
   computed once from the FP32 parent:
   `imp(m) = ||w2[m,:]||2 * (||w1[:,m]||2 + ||w3[:,m]||2)`.
   Lowest-importance channels removed, same fraction in every layer.
   Points: **CH-25** (25% removed), **CH-50** (50% removed).
   Pattern: kept-channel index list per layer (u16 stream).
2. **HEAD — attention head pruning.** Kind-1 (attention) layers only.
   Remove whole heads: rows h*64..h*64+63 of wq/wk/wv and the matching
   columns of wo. Importance:
   `imp(h) = ||wq_h||F*||wo_h||F + ||wk_h||F*||wv_h||F`.
   Point: **HEAD-2** (2 of 8 heads removed per attention layer).
   Pattern: kept-head bitmask per attention layer.
   Kind-0 layers are excluded: their recurrent state mixes heads
   through w_decay [D x H], so a "head" there is not an independent
   block; claiming it as one would be structure theatre.
3. **B24 — 2:4 block sparsity.** Applied to the seven big matrices of
   every layer (wq, wk, wv, wo, w1, w3, w2). Within each stored row,
   consecutive blocks of 4 elements keep the 2 largest by |w|; the
   other 2 are zero. Point: **B24** (50% zeros in those matrices).
   Pattern: per block, which pair survives (6 possibilities), packed
   3 bits per block.
   wte is excluded from B24: it is the tied input/output interface;
   zeroing embedding entries is vocabulary surgery, not weight
   sparsity, and is out of scope for this engine.

## Storage format (SPK1)

A sparse artefact must decode to the full model; nothing is dropped
silently.

- Header: magic, format version, config, per-tensor records.
- Values: surviving weights quantised INT8, symmetric per stored row,
  one f32 scale per row (the estate's INT8 line is proven delta-0 on
  the battery; per-row scales are strictly finer than the served
  artefact's encoding). wte stored dense INT8 the same way. Small
  tensors (rms_mix, rms_ffn, rms_final, decay set) stored raw FP32 —
  0.13% of parameters; counted.
- Pattern streams: CH index lists, HEAD masks, B24 pair codes, each
  stored as its own stream.
- **Counting (the anti-cheat rule):** stored bytes = header + raw f32
  scales + DEFLATE(values stream) + DEFLATE(pattern stream), every
  component reported separately, plus the raw uncompressed total and
  the pattern stream's empirical Shannon entropy. The zero-pattern is
  data and is never treated as free.
- Counts per programme §2: unique learned params 19,692,080 (parent);
  stored params = surviving values actually present; both densities
  reported (stored density = unique params / true stored bytes).

## Capability measurement

For each point, two reconstructions, both as full CINF files with the
FNV-1a checksum recomputed:

- **(P) FP32-pure:** parent FP32 values, pruned entries zeroed.
  Isolates the structural cost of sparsity alone.
- **(A) Artefact-true:** the SPK1 artefact decoded (INT8 dequantised,
  pattern expanded). This is the candidate artefact's real behaviour.

Each reconstruction gets: the strict 50-item battery (v1-eval,
neural-only line) and the held-out NLL probe (bc-train probe) on the
shared harness, plus unedited sampler output for (A). The FP32 parent
is run on the same harness as this engine's own baseline line.

## What would make this engine report failure

- A structure whose pattern overhead eats its value savings: reported
  as losing, with both numbers.
- A point whose battery falls below the parent line or whose loss
  delta exceeds the Guardian tolerance (+0.05): reported as a
  capability loss, full stop. The Guardian decides acceptance; this
  engine only measures.
- No recovery fine-tuning anywhere in this engine (programme rule).

## Risks named in advance

- At 50% density targets, B24's pattern entropy may rival its value
  entropy; the counting rule exists to catch exactly this.
- This checkpoint's battery baseline is 1/50: the battery is a coarse
  instrument. Held-out loss is the sensitive instrument; both are
  printed for every point, and no point will be described as
  "lossless" — the word is reserved for claim type (a), which no
  sparsity point can ever be.
