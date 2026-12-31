# Density Engine 4 — SPARSITY: results

_Programme: DENSITY-ENGINES-PROGRAMME.md §7. Gate: G-D3. Branch:
`density/sparsity`. Status: EXPERIMENTAL. Every artefact below is a
CANDIDATE for the Ratchet Guardian; this engine accepts nothing.
Claim type: (b) capability-preserving candidates throughout — no
sparsity point is or can be "lossless"; the word is not used for them.
Design and pre-registration: `docs/v1/DENSITY-SPARSITY-DESIGN.md`
(committed before measuring). Format reference implementation:
`tools/sparsity/sparse_format.cor` (12/12 known-answer checks).
Run records: `/root/cordon-diagnosis/runs/engines/sparsity-run/`,
recovery record `RECOVERY-DENSITY-SPARSITY.md` alongside._

## Subject and parent line

Cordon One s90163 (19,692,080 params; FP32 CINF 78,772,468 B;
sha256 6cbe9fc7...fe38). Parent measured on the shared harness by this
engine: **strict battery neural 1/50; held-out NLL 3.32228** — the
recorded baseline, reproduced exactly.

## The curve (G-D3)

Stored bytes are SPK1 totals: header + raw f32 scales + raw FP32 small
tensors + DEFLATE(values) + DEFLATE(pattern), pattern counted, always.
Density = unique learned params (19,692,080) / true stored bytes.
Capability per point: (P) = FP32-pure reconstruction (structure only),
(A) = artefact-true reconstruction (what the SPK actually decodes to).

| Point | Structure | Stored values | SPK bytes | Params/byte | NLL (P) | Δ (P) | NLL (A) | Δ (A) | Battery (P) | Battery (A) |
|---|---|---|---|---|---|---|---|---|---|---|
| HEAD-2 | 2/8 heads removed, attention layers | 18,905,648 | 17,511,167 | **1.1245** | 3.33138 | +0.0091 | 3.33249 | +0.0102 | 0/50 | 0/50 |
| CH-25 | 25% MLP channels removed | 16,448,048 | 15,304,039 | **1.2867** | 3.54539 | +0.2231 | 3.54751 | +0.2252 | 0/50 | 0/50 |
| CH-50 | 50% MLP channels removed | 13,204,016 | 12,350,890 | **1.5944** | 4.38336 | +1.0611 | 4.38254 | +1.0603 | 0/50 | 0/50 |
| B24 | 2:4 blocks, all big matrices | 10,058,288 | 11,215,113 | **1.7559** | 3.70603 | +0.3838 | 3.70837 | +0.3861 | 0/50 | 0/50 |

Reference lines: FP32 0.25 params/B (battery 1/50, NLL 3.32228);
served INT8 0.955 params/B (battery delta 0). The quantisation
programme, on the same checkpoint and the same harness, produced one
capability-preserving point — int8g512: 1.0764 params/B at NLL
delta +0.0009 (battery 2/50) — and an int4clip line at 1.72-2.18
params/B on paper whose harness measurements were NLL ~ 6.44-6.46
(delta ~ +3.12) and battery 0/50: density whose capability did not
survive, the exact failure the counting doctrine exists to expose
(their programme's own interpretation of its probe numbers is
theirs; the figures here are as recorded in its run logs). Against
that record, HEAD-2 below is a genuinely competitive point, not a
footnote.

## Reading the curve

- **The battery cannot arbitrate here.** Its parent baseline is 1/50;
  every point scores 0/50 because the single passing item flips under
  any perturbation (the same item the quantisation programme's INT8
  happened to preserve and its INT4 happened to flip to 2/50 — the
  instrument resolves single items, not quality). Held-out NLL is the
  sensitive instrument and is what the readings below rest on. Under
  the Guardian's registered rule (battery non-inferior AND loss delta
  ≤ +0.05), HEAD-2 passes the loss term and fails the battery term on
  that one item; the Guardian decides what that means. This engine
  reports both numbers and recommends on the loss line.
- **HEAD-2 is the only capability-preserving point by the loss
  instrument**: delta +0.010 (A) at 1.1245 params/B — a 17% density
  gain over the served INT8 artefact, and slightly denser than the
  quantisation programme's int8g512 (1.0764 at delta +0.0009), for a
  loss movement inside the Guardian tolerance. The two points are
  the current capability-preserving frontier — one from width, one
  from structure — and they compose in the pipeline's order
  (structure first, then quantise the survivors). Attention heads
  in the kind-1 layers are the one genuinely redundant structure
  found.
- **MLP channels are not redundant in this checkpoint.** Removing the
  *least important quarter* by magnitude already costs Δ +0.223;
  half costs Δ +1.061. Magnitude-ranked channel importance does not
  find slack — the MLP's capacity is used, not padded. CH-50 is a
  capability loss, full stop, at any density.
- **B24 buys the most density and pays for it twice.** 49% of values
  removed → Δ +0.384, and the zero-pattern costs 1,699,329 B DEFLATE
  (1,806,336 B raw; empirical entropy 12,451,484 bits ≈ 1.56 MB) —
  15.2% of the artefact is pattern, not values. Per surviving value,
  B24's values stream (0.926 B/value) is no cheaper than CH-50's
  (0.919 B/value): 2:4 keeps the *largest* magnitudes, whose INT8 codes
  carry the most entropy. The pattern tax plus the survivor-entropy
  effect together erase most of the naive 2× expectation: 1.7559, not
  ~2.9, params/B.
- **The format is not the bottleneck.** (A) − (P) loss deltas are
  ≤ 0.002 at every point: encoding survivors as per-row INT8 costs
  almost nothing beyond the structural cost. SPK round-trip was
  verified byte-exact (decode == artefact stream) for all four points
  inside the measurement tool before any capability run.

## Which structures tolerated pruning, which collapsed

- Tolerated: **attention heads** (2 of 8 in the three RoPE layers) —
  near-free at this scale of removal.
- Strained: **2:4 block sparsity** — works mechanically, pattern
  honestly counted, but capability cost per density gained is the
  worst ratio on the curve after CH-50.
- Collapsed: **MLP channel removal** beyond a quarter; at 50% the
  model is measurably a different, worse model (Δ +1.06, sampler
  output visibly degraded; B24's think-mode sampler degenerates into
  repeated characters, also printed in the run logs, unedited).

## The honest ceiling of sparsity on this checkpoint

Structured magnitude pruning of s90163, without recovery training,
tops out at **HEAD-2: 1.1245 params/B within tolerance** — and ~1.29
params/B (CH-25) if a delta ~ +0.22 loss is ever judged acceptable,
which under the current Guardian tolerance it is not. There is no
path on this curve to the ladder's 20-50 params/B rung: the honest
capability-preserving frontier on this checkpoint today is
~1.08-1.12 params/B (int8g512 from width, HEAD-2 from structure),
and every measured point beyond it — int4clip at 1.72-2.18
(delta ~ +3.12), CH-25 at 1.29 (delta +0.22), B24 at 1.76
(delta +0.38) — pays capability for density. This checkpoint's
weights are *dense with function* in every structured direction
tested. Sparsity's
role in the composition pipeline, on this evidence, is a minor
structural trim (heads) ahead of quantisation — not a density engine
in its own right for this model. If a future checkpoint is trained
with sparsity in the loop, this verdict is revisitable; for s90163 it
is final.

## Artefacts (all CANDIDATE, none accepted, none served)

Run dir `variants/`: `head2.spk` (sha256 724452a1...),
`ch25.spk` (9978f792...), `ch50.spk` (4ac56a61...), `b24.spk`
(e34070ed...), each with `-P.cinf` / `-A.cinf` reconstructions and a
manifest in `manifests/` carrying the §2 count table (unique /
stored / generated=0) and both capability lines. Resident density is
0.25 for every point in the current runtime (it expands to dense
FP32); this engine claims stored density only and makes no speed or
residency claim.

## Verification on the landed tree

Full conformance suite on branch `density/sparsity` (base 4537deb +
this engine's four commits): **ALL 131 TESTS PASSED** (the base
suite's 130 plus the SPARSE-FORMAT test), including the compliance
gate's verbatim line: `COMPLIANCE: PASS - no foreign implementations
beyond 29 inventoried migration blocker(s)`. Two earlier suite
attempts on this tree stopped on the suite's known /tmp
idempotency defect (stale /tmp/cordon-* directories from prior runs
blocking binary links — the same defect recorded in the main
integration package); the stale directories were removed and the
third attempt ran clean end-to-end.

## Process notes (recorded, not hidden)

- The estate FNV-1a offset basis is 1469598103934665603, not the
  textbook constant; the tool's first checksum check caught the
  discrepancy against the real loader.
- A row-indexing defect in the first tool build made every row
  quantise row 0's values; it was caught because DEFLATE sizes were
  implausibly small, fixed, and all artefacts re-measured. The
  byte-accounting table above is from the fixed tool.
- This branch was first built on a stale local ref (6f0dc34, pre-
  language-programme); the suite's compliance gate failed there on
  the base tree's own 41 violations — none of them this engine's.
  The branch was rebased onto the true branch tip (4537deb) and the
  suite re-run; the compliance result in this engine's final record
  is from the rebased tree.
- The eval driver twice waited on a completion marker that the
  scale programme's driver had echoed to its own stdout instead of
  its progress log (then on a pgrep pattern that matched the driver's
  own ancestor). Both waits were diagnosed from process state, the
  scale programme's records were not modified, and the delay is the
  reason this engine's measurements landed after the quantisation
  curve rather than beside it.
