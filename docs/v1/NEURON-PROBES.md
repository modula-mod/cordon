# Neuron Probes — what one learned operation did inside the model

Workstream 1 of the Cordon Mind track, 2026-12-30. Tool:
`tools/mind/mind_probe.cor` (Cordon; modes `toknum`, `actdump`, `wdelta`).
Checkpoints, both read-only: base **s2400** (gate run final; place value
essentially absent: 1/60 fit, 2/60 gen) and **pv-l1-a1** (one 800-step
ACE burst on a pv+code mix; 59/60 fit, 54/60 gen on unseen operands,
6/60 on unfamiliar phrasing). Both scores re-verified with this track's
own build before probing. Probe set: a controlled grid — all 90
two-digit numbers x 3 trained formats (digit_value, digit_at,
parts_missing), teacher-forced. Readout: leave-one-out nearest-centroid
accuracy (a deliberately weak linear probe) and per-unit one-way
F-ratios. Chance levels: tens 0.111, ones 0.100, value (90-way) 0.011.
Analysis scripts and raw dumps are research scaffolding kept outside
the repo tree (`/root/mind-runs/` on the VPS).

## 1. Tokenizer facts (measured, `toknum`)

- Vocab 768 = 256 byte tokens + 512 merges. The only all-digit tokens
  are the ten single bytes '0'..'9'. **There are no multi-digit tokens**:
  '95' -> ['9','5'], '328' -> ['3','2','8'], '123456' -> 6 tokens.
- The merges are English fragments ('er', ' the ', ': ', 'what ').
  Numbers are already digit-per-token; place must be composed by the
  network from sequence position and state. (This reshapes the
  representation question — see REPRESENTATION-EXPERIMENTS.md.)

## 2. Weight-delta geography (s2400 -> pv-l1-a1, relative L2 change)

- **Embeddings moved most**: `wte` rel delta **0.468** — and `wte` is
  tied (inf_core.cor: logits = x_norm_f . wte), so the burst rewrote
  both how tokens are read and how answers are written.
- Within every layer, **output projections moved 3-4x more than input
  projections**: wo rel 0.18-0.25, FFN w2 rel 0.25-0.37 (rising with
  depth; L5 w2 = 0.371) vs wq/wk/wv/w1/w3 rel 0.06-0.09.
- RMS gain vectors barely moved (rel ~0.003-0.005): no channel
  rescaling; the change is directional, in the matrices.
- Delta-rule parameters (even layers only) retuned substantially:
  w_decay rel 0.14-0.25, w_beta rel 0.13-0.18.
- The change is **distributed across the whole stack**, not localised:
  every layer moved comparably. One burst did not carve a small
  place-value circuit; it re-aimed the network.
  (Caveat: the a1 mix also contained code items, so deltas are
  pv+code, not pv-pure.)

## 3. Activation probes — the pair code

At **numlast** (the position of the number's last digit token),
residual stream (xin), 90-way VALUE decodability:

| layer | base s2400 | pv-l1-a1 |
|---|---|---|
| L1 | 0.348 | **0.978** |
| L2 | 0.030 | **0.889** |
| L3 | 0.000 | **0.904** |
| L4 | 0.015 | 0.633 |
| L5 | 0.007 | 0.637 |
| x_final | 0.007 | 0.604 |

FFN hidden (h_act) at numlast tells the same story earlier: value
0.533 at L0 in the base (partial), rising to **0.985** after the burst,
0.83-0.86 at L1-L2.

But the marginals expose the shape of what was learned:

- **Ones** at numlast: 1.000 before and after (it is the current token;
  identity, not learning).
- **Tens** at numlast (xin): 0.22-0.27 before, **0.20-0.28 after —
  unchanged.** The tens digit, as an independent variable, is no more
  linearly readable after the burst than before.
- Joint value at 0.89-0.98 with the tens marginal at ~0.25 means the
  code is **entangled**: each (tens, ones) pair has its own cluster,
  but the clusters are not arranged as a tens x ones grid. The model
  learned a **pair code**, not a factorised place code. There is no
  reusable "tens" variable in the residual stream for a new context
  to read.

At **promptlast** (the answer-decision position), the burst installed a
**format-conditioned readout** (xin, L2-L5, per format, after burst):

| format | asked digit decodes | other digit |
|---|---|---|
| digit_value (ask tens) | tens **0.99-1.00** | ones 0.13-0.22 |
| digit_at (ask ones) | ones **0.97-0.99** | tens 0.13-0.18 |
| parts_missing (ask ones) | tens 0.90-0.99 (!) | ones 0.16-0.44 |

parts_missing is the exception that fits the trace story: its answers
are produced after a think-trace, and its decision position carries
the tens (the decomposition's first part) rather than the asked ones —
the computation is deferred into the trace.

A second, quieter finding: in the BASE model, pooled promptlast
ones-accuracy is 0.115 while per-format accuracies are 0.578 / 0.567 /
0.000 — a Simpson-type effect showing the base model's digit geometry
at the decision position is **format-specific** (pooled centroids mix
incompatible geometries). After the burst the per-format readout is
near-perfect but the pooled figure only reaches ~0.50: the geometry
is still format-bound, now sharply so.

## 4. Unit selectivity — no place neurons appeared

Per-unit F-ratios at numlast (xin), units with F > 10:

| | tens-selective units / layer (L1-L5) | max F |
|---|---|---|
| base | 23, 10, 32, 12, 15 | 53 |
| after burst | 12, 7, 13, 5, 3 | 25 |

Ones-selective units went the other way: 328-491 per layer before,
**~512 of 512 after** — ones information became fully distributed.
Single-unit tens selectivity FELL while population value decodability
rose to 0.98. Whatever the burst built, it is a distributed population
code, not dedicated place units.

Control: at the first prompt position, every measure sits at chance in
both checkpoints (tens 0.111, ones 0.100, value 0.011, all layers) —
the probes are not leaking artefacts.

## 5. What this explains, and what it predicts

The behavioural profile of pv-l1-a1 — 54/60 on trained formats with
fresh operands, 6/60 under rephrasing — is exactly what a distributed,
format-bound pair code predicts: the operation was learned as a set of
format-specific input->answer geometries, not as a portable operation
over a place variable. The model did not fail to learn; it learned
the *shallower* of the two available solutions, and the burst's
objective cannot distinguish them on trained formats.

Predictions this evidence licenses (falsifiable by Workstream 2):
1. Explicit place markers (arm R1) should produce a measurably
   different internal geometry — a factorised tens readout at numlast
   — IF notation is the binding constraint. If R1 also yields a pair
   code, the constraint is architectural/objective, not notational.
2. Composition (carry) will struggle precisely where it must READ the
   tens as a variable (carrying it into the next column) rather than
   recognise the pair — watch carry L1's failure samples for
   pair-recognition errors vs variable-use errors.
3. Phrasing robustness will not come from more of the same bursts:
   the geometry is bound to format, so phrasing diversity must be in
   the data (as the atomic programme has already ordered) — or the
   objective must reward format-invariant codes.

## 6. Limits of this evidence

Nearest-centroid is a weak probe: failure to decode does not prove
absence of information (a nonlinear readout might find more), and
decodability does not prove the model USES the information. n = 270
items, one operation, one burst, one seed. The weight deltas mix pv
and code training. These are first measurements, offered as the
empirical base for the representation experiments — not as settled
neuroscience of a 19.69M model.
