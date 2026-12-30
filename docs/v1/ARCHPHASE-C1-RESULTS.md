# Model Architecture Phase — Arm C1 results: auxiliary factorised heads

Status: EXPERIMENTAL arm result. The checkpoint is EXPERIMENTAL; the
lineage does not move; nothing here is a serving candidate.

Protocol: `docs/v1/MODEL-ARCHITECTURE-PHASE.md` §7 (arm C1), adopted
2026-12-30 (arm order C1 → B1 → B2 → A2a). Burst discipline identical
to the representation investigation's arms: from s2400, the frozen
180-row place-value pool (train-r0.tsv), 800 steps, LR 1.5e-4,
grad-accum 16, seed 501001, base step 2400. Slot discipline held: the
burst fired only after the investigation's final burst (R2) finished
and its checkpoint was on disk (burst launched 13:24 UTC, done
14:42 UTC).

## The arm

Two training-only linear heads (D→10 each, 10,240 parameters total,
zero-initialised) read the residual stream (post-final-norm, the
vector the LM head reads) at the last token of every number span in
the prompt — numlast generalised to every prompt number — and are
trained with cross-entropy to predict that number's tens digit and
ones digit as separate targets. Auxiliary loss weight λ = 0.1, fixed
in advance. Targets are derived mechanically from the pool's own
prompt tokens (digit runs parsed from the token stream); no new
items, dataset composition unchanged. The heads exist only in the
trainer: they are never written to a checkpoint and add zero serving
parameters. Implementation: `tools/ace/ace_model.cor` (`burstc1`,
commit d17ed39) plus one additive, default-zero gradient hook in
`inf/inf_core.cor` (`InfBuf.dxnf_aux`, accumulated into the
final-norm input gradient; stock callers never stage it).

Pool scan (supervision actually delivered): 261 auxiliary positions
over the 180 pool items, max 2 per item, 0 items with no position.

Transplant / step-0 checks (required exact, were exact):
- Stock rebuild (this clone, unmodified sources) 25-step burst from
  s2400 reproduces the stock binary bit-for-bit: step-25 window loss
  1.8229961573286042, checkpoint manifest
  c71ed96fd846b9e40af924a6ee78d8f250b90d098fb73b64bbbe496814b7d813,
  cold_loss 0.36571483851665526 — identical in all three.
- 1-step `burstc1` vs 1-step stock `burst` from s2400 (same seed):
  model.cinf / m.cinf / v.cinf SHA-256 identical
  (8ff9a12b…, 36004c04…, 2ba36f6a…), cold_loss identical
  (4.401371980183466). Zero-initialised heads contribute exactly zero
  gradient at step 0, as designed.

Auxiliary head accuracy over the burst (25-step window means; the
heads' own readout — the kill-criterion evidence):

| step | aux loss | tens acc | ones acc |
|---|---|---|---|
| 25 | 4.412 | 0.333 | 0.319 |
| 50 | 3.549 | 0.462 | 0.650 |
| 100 | 1.751 | 0.740 | 1.000 |
| 200 | 0.190 | 1.000 | 1.000 |
| 400 | 0.006 | 1.000 | 1.000 |
| 800 | 0.001 | 1.000 | 1.000 |

## Headline: the WS1 neuron probe (pre-registered)

numlast, xin (residual stream), leave-one-out nearest-centroid,
identical tooling to WS1 (`tools/mind/mind_probe.cor` actdump —
re-dump of s2400 verified byte-identical to WS1's recorded dump —
plus `analyse_act.py`), 90 numbers × 3 formats. Dumps:
`runs/archphase/results/dump-r0.tsv`, `dump-c1.tsv` (diagnosis tree).

| checkpoint | L1 tens | L1 value | L2 tens | L2 value | L3 tens | L3 value |
|---|---|---|---|---|---|---|
| s2400 (base) | 0.248 | 0.348 | 0.237 | 0.030 | 0.274 | 0.000 |
| R0 (control burst) | 0.178 | 0.948 | 0.156 | 0.763 | 0.178 | 0.774 |
| C1 | 0.337 | 0.996 | 0.556 | 0.996 | **0.693** | **0.996** |

C1 continues rising with depth: L4 tens 0.833, L5 tens 0.948, value
1.000 at both; ones 1.000 at every layer for R0 and C1. Tens-selective
units (F>10) at numlast/xin, L1/L2/L3: base 23/10/32 → R0 3/2/6 →
C1 21/76/112 (C1 L5: 307).

Pooled-vs-per-format gap at promptlast (xin); gap = mean of
per-format accuracies − pooled accuracy:

| checkpoint | layer | gap tens | gap ones | gap asked-digit |
|---|---|---|---|---|
| R0 | L2 | +0.004 | +0.070 | +0.081 |
| R0 | L3 | −0.004 | +0.041 | +0.078 |
| C1 | L2 | +0.048 | +0.067 | +0.037 |
| C1 | L3 | +0.044 | +0.041 | +0.052 |

## Full behaviour matrix (sealed sets, exact-match)

| set | R0 (control) | C1 | Δ |
|---|---|---|---|
| fit | 60/60 | 59/60 | −1 |
| unseen operands (gen) | 57/60 | 57/60 | 0 |
| phrasing 1 | 7/60 | 7/60 | 0 |
| phrasing 2 | 5/60 | 3/60 | −2 |
| carry spot-probe | 0/60 | 0/60 | 0 |
| code fit | 0/15 | 0/15 | 0 |
| code var | 0/16 | 0/16 | 0 |

Unedited generations, C1: unseen-operand items answer cleanly
("65", "92", "8" — exact); phrasing items fail in the same family as
the control, e.g. phr2: `<|think|>Add the parts: 20 is 24 + 4 = 24..
The number is 24.<|answer|>2` (expected 60) against R0's
`<|think|>The blank is the ones part of 60, which is 6.<|answer|>60`.

Checkpoint: `/root/cordon-diagnosis/runs/archphase/ckpt/c1`
(manifest e13c84cbe8e55c6e7d3936e92fff9c6f20f029d0f12d73b68da894bc3d75dfd3,
cold_loss 0.0011386766668249233, hash-verified freeze with cursor —
weights + optimiser + cursor, per house rule). EXPERIMENTAL.
Trainer commit: d17ed39 on `cordon-one/first-useful`.

## Verdict (pre-registered language)

**C1 FACTORISES.** At L3 the tens marginal is 0.693 (criterion
≥ 0.60) with 90-way value 0.996 at the same layer (criterion ≥ 0.85)
and the pooled-vs-per-format gaps at the answer position are
+0.044/+0.041/+0.052 (criterion ≤ 0.15). The control burst moved the
tens marginal the other way (0.156–0.178, below the base band) while
raising value — the pair code tightened. **The objective was the
gap**: the base objective never asked the residual stream to
separate tens from ones at the number; adding that ask at λ = 0.1,
with no new data, installed the factorised code. Capacity does not
bind at this scale — by L5 the same 512-wide stream carries the pair
(value 1.000) and both marginals (tens 0.948, ones 1.000) at once.

**And the §7 kill criterion's second clause is also met, and is
recorded with equal weight:** head accuracy saturated (1.000/1.000
from step 200) yet phrasing transfer did not move at all (phr1
7/60 = control; phr2 3/60 vs control 5/60), unseen operands are
identical (57/60), and the answer-decision position (promptlast) is
statistically indistinguishable from the control. Auxiliary
supervision factorises the representation; it does not produce
transfer. Per the protocol it is never retried at higher λ as a
transfer lever. The binding constraint on the matrix sits downstream
of the number representation — in how the decision pathway binds the
asked digit under surface variation — not in capacity and not in the
numlast code.

What this unlocks, per the adopted order: **B1 next.** The ladder
question reopens — nothing in this arm's evidence supports paying
parameters for capacity the model demonstrably does not need yet.
Notes for B1: (1) aim at the decision pathway / format binding, not
the variable's existence — the variable is now provably present at
numlast from L3 onward; (2) C1's auxiliary loss is a proven, cheap
representation guard (λ = 0.1, zero serving cost): holding it during
B1's bursts keeps the factorised baseline in place so an
architectural change is measured against a factorised representation
rather than re-litigating the pair code — a guard, not an escalation,
and not a transfer mechanism.
