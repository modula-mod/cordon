# Model Architecture Phase — Arm B1 results: place-class embeddings

Status: EXPERIMENTAL arm result. The checkpoint is EXPERIMENTAL; the
lineage does not move; nothing here is a serving candidate.

Protocol: `docs/v1/MODEL-ARCHITECTURE-PHASE.md` §6 (arm B1), adopted
2026-12-30 (arm order C1 → B1 → B2 → A2a), with the two C1-informed
amendments mandated when B1 was dispatched: (1) C1's auxiliary
tens/ones heads stay active during the burst at the same λ = 0.1, as
a representation guard — B1 is measured against a factorised
representation, not a re-litigation of the pair code; (2) B1's
question is behavioural — the headline is the full sealed matrix plus
the WS1 probe at BOTH numlast and promptlast (the decision position
is where C1 showed no movement). Burst discipline identical to the
representation investigation's arms and to C1: from s2400, the frozen
180-row place-value pool (train-r0.tsv), 800 steps, LR 1.5e-4,
grad-accum 16, seed 501001, base step 2400. No new items, no dataset
changes; the stop rule stands.

## The arm

A learned table of 5 place classes × D = **2,560 parameters**,
zero-initialised, added to the token embedding whenever the token is
a digit. The class is computed from the token stream itself (digit
tokens are ids 48–57); the R0 rendering is untouched — no text
change, no notation change. Implementation: two additive, default-off
hooks in `inf/inf_core.cor` (`InfBuf.place`/`dplace`/`place_on` for
the chunk path, `InfStepScratch.place`/`place_on`/`place_run` for the
streaming path) and `burstb1`/`probeb1` in `tools/ace/ace_model.cor`.
The table carries its own AdamW (the C1 heads' schedule and bias
corrections, no weight decay), stepped once per optimiser step from
the per-lane gradients the backward stages in `buf.dplace`. Because
the table is a serving parameter it is frozen with the checkpoint —
in a sidecar (`place.bin`: weights + Adam moments, FNV-1a checksummed,
CINF byte conventions) covered by the freeze manifest, so the CINF
format and every stock reader stay untouched. The aux heads remain
training-only, exactly as in C1.

**Amendment A — class semantics (deviation from §6, argued).** §6
specifies the class as *distance from the end of the current digit
run*. That quantity is not a causal function of the stream: a
streaming server consuming a generated digit cannot know how many
digits will follow it, so training (chunk forward, full sequence
visible) and serving (one token at a time) could never agree on the
class of a generated digit — the arm would be measured through a
train/serve skew of unknown size on every generated number. The
implementation therefore uses the causal sibling: **rank within the
run counted from the run's start** (0 = first digit, 1 = second,
2 = third, 3 = fourth-or-later; the fifth row, non-digit, is
allocated but never added, so it stays exactly zero). Rank-from-start
is a function of the prefix alone — identical in the chunk forward,
the streaming step and the probe dump — and at every completed run
the pair (rank, run length) determines the end-distance exactly, so
no place information is lost at any position where a decision is
actually read out (the prompt is fully consumed before the answer is
generated). What the arm tests is unchanged: place handed to the
model as an input feature, on the same data, against a factorised
representation.

**Amendment B — the guard changes the comparison.** With the aux
heads active, B1 is not "B1 alone vs R0"; it is "C1 + place table vs
C1". The matrix and probe tables below therefore carry C1 as the
primary baseline and R0/base for context.

Pool scan (supervision actually delivered; from the burst banner):
auxiliary positions 261 over the 180 pool items, max 2 per item, 0
items with no position (identical to C1 — same pool, same parser).
Place positions: 1,117 digit input positions over the pool, per-class
histogram c0 = 682, c1 = 435, **c2 = 0, c3 = 0** — the frozen pool
contains no run of 3+ digits in any input position, so classes 2 and
3 (and the never-added non-digit row 4) receive no gradient in this
arm and stay exactly zero. Recorded as a property of the frozen pool,
not of the arm: on this protocol the table's live feature space is
{first digit of a run, second digit of a run}. Any future pool with
3+-digit numbers exercises the remaining rows unchanged.

## Pre-registered judgement (written before the burst was scored)

Judgement language (Andrei, 2026-12-30, MISSION point 3): B1 is
judged on **actual behavioural transfer, unfamiliar phrasing and
independent reasoning — internal representations alone do not
constitute intelligence.** The probe is therefore the guard and the
mechanism evidence; the verdict rests on the matrix.

**Guard criterion.** The WS1 probe on the B1 checkpoint must confirm
the factorised representation survived: numlast tens marginal
≥ 0.60 at ≥ 1 of L1–L3 (xin) with 90-way value ≥ 0.85 at the same
layer. If the guard fails, the behavioural readout is void — the arm
is recorded as a guard failure (the input-side feature disrupted the
code the heads installed), not as a behavioural answer.

**B1 works** (behavioural movement with the guard holding):
phrasing-2 improves by ≥ 5 items over C1's 3/60 (i.e. ≥ 8/60) OR
phrasing-1 improves by ≥ 5 items over C1's 7/60 (i.e. ≥ 12/60), with
unseen operands no more than 2 below C1's 57/60 and fit ≥ 58/60.
Carry and code are spot checks: any nonzero carry is noteworthy but
not required (neither C1 nor any notation arm moved it).

**Representation-only result** (the C1 pattern repeated): the guard
holds and the probe factorisation holds or improves, but phr1, phr2
and gen all land within ±2 items of C1. Verdict language, registered
in advance: place-as-input-feature does not bind the asked digit at
the decision position either. That rules OUT place *information
availability* — at the number (C1) and at the input (B1) — as the
binding constraint, and rules IN the readout itself: how the
promptlast state is queried under surface variation. For B2 the
consequence is registered now, before B1's numbers exist: B2's
register is a state-side mechanism (written at digits, read
everywhere), so it is not refuted by a representation-only B1 — but
a B2 win on probe geometry alone must be pre-declared insufficient;
B2 is judged at promptlast and on the matrix, or it is C1/B1's
lesson repeated a third time.

**Guard failure**: numlast tens < 0.60 at every layer. Then the
place table actively hurt the factorised code, B1 is recorded as a
negative result about input-side additive features at this scale,
and the C-family objective levers inherit the question.

Promptlast marginals (tens / ones / value, xin, L1–L5) are reported
for base / R0 / C1 / B1 side by side regardless of outcome — the
decision position is the arm's subject.

## Transplant / step-0 checks (required exact, were exact)

- Stock path, this clone with B1 sources: a 25-step stock `burst`
  from s2400 reproduces the verified stock result bit-for-bit —
  step-25 window loss 1.8229961573286042, checkpoint manifest
  c71ed96fd846b9e40af924a6ee78d8f250b90d098fb73b64bbbe496814b7d813,
  cold_loss 0.36571483851665526 — the same three values arm C1
  recorded against unmodified sources. The B1 hooks are inert with
  place_on = 0.
- 1-step `burstb1` vs 1-step stock `burst` from s2400 (same seed):
  model.cinf / m.cinf / v.cinf SHA-256 identical
  (8ff9a12b…, 36004c04…, 2ba36f6a… — also the same three hashes C1
  recorded for its 1-step check), step-1 main loss identical
  (3.77145324246015). The zero-initialised table and the
  zero-initialised heads contribute exactly zero gradient to the
  shared weights at step 0; the arm starts from s2400's exact
  function and step-1 update. The table itself steps as designed:
  after 1 step, rows 0/1 have L2 norm 0.00015178926, rows 2/3/4 are
  exactly 0 (see the pool scan). burstb1's step-1 cold_loss
  (4.401272967026224) is evaluated with the stepped table installed
  and therefore differs from stock's (4.401371980183466) by exactly
  the table's one-step effect; equality is a step-0 property and is
  what the hash check proves.
- Serving path: `probeb1` with an all-zero sidecar on s2400
  reproduces this build's stock `probe` output on the fit set
  byte-for-byte, and that stock probe reproduces the C1 binary's
  output byte-for-byte. `actdumpb1` with the zero sidecar on s2400
  reproduces the verified WS1 re-dump of s2400 byte-for-byte
  (103,650,807 bytes), as does this build's stock `actdump`.

## Headline: the WS1 neuron probe — the guard FAILED in the registered window

Checkpoint: manifest
d936166c968d6adaacff604de1942cc66227a1c2a55706dc6a18b4a6f8e70a11,
cold_loss 0.12750301459520014. Place rows after 800 steps: class 0
norm 0.11715, class 1 norm 0.14818, classes 2/3/4 exactly 0 (no
gradient — see the pool scan). Analysis:
results/analysis-base-b1.txt (base + B1), results/analysis-r0-c1.txt
(R0 + C1); dumps results/dump-b1.tsv, results/dump-r0.tsv,
results/dump-c1.tsv, /root/mind-runs/dump-s2400.tsv. All figures are
xin leave-one-out centroid accuracies, n = 270.

Numlast tens marginal, L1–L5:

| | L1 | L2 | L3 | L4 | L5 |
|---|---|---|---|---|---|
| base s2400 | 0.248 | 0.237 | 0.274 | 0.270 | 0.252 |
| R0 | 0.178 | 0.156 | 0.178 | 0.163 | 0.167 |
| C1 | 0.337 | 0.556 | **0.693** | 0.833 | 0.948 |
| B1 | 0.133 | 0.378 | 0.470 | 0.663 | 0.859 |

Numlast value, L1–L5: base 0.348 / 0.030 / 0.000 / 0.015 / 0.007;
R0 0.948 / 0.763 / 0.774 / 0.674 / 0.685; C1 0.996 / 0.996 / 0.996 /
1.000 / 1.000; B1 0.993 / 0.933 / 0.967 / 0.981 / 0.993. Numlast ones
is 1.000 at L1–L5 for R0, C1 and B1 alike.

**Guard reading.** The registered criterion — numlast tens ≥ 0.60 at
≥ 1 of L1–L3 with value ≥ 0.85 at the same layer — is **NOT met**:
B1 peaks at 0.470 (L3) inside the window. The factorised code is
displaced, not destroyed: value stays ≥ 0.93 at every layer, tens
reaches 0.663 at L4 and 0.859 at L5, and the hact readout climbs to
0.974 at xfin. But the displacement is exactly what the guard was
written to catch: adding the place vector to the tied digit
embeddings perturbed the input geometry C1's code was built on, and
the network re-derived the factorisation one layer deeper at lower
fidelity. B1's tens marginal is below C1's at **every** layer L1–L4.

Promptlast (the decision position) tens marginal, L1–L5:

| | L1 | L2 | L3 | L4 | L5 |
|---|---|---|---|---|---|
| base s2400 | 0.144 | 0.389 | 0.263 | 0.315 | 0.281 |
| R0 | 0.115 | 0.770 | 0.763 | 0.663 | 0.667 |
| C1 | 0.174 | 0.748 | 0.744 | 0.696 | 0.678 |
| B1 | 0.193 | 0.656 | 0.641 | 0.570 | 0.556 |

Promptlast ones, L1–L5: base 0.100 / 0.115 / 0.104 / 0.104 / 0.052;
R0 0.156 / 0.307 / 0.337 / 0.485 / 0.485; C1 0.304 / 0.326 / 0.352 /
0.422 / 0.422; B1 0.244 / 0.311 / 0.326 / 0.496 / 0.470. Promptlast
value is ≈ 0.000 at every layer for all four checkpoints — the
decision position never carries the joint value, in any arm so far.

The decision position did not gain from the input-side place
feature; it lost. Promptlast tens fell ~0.09–0.13 against C1 at
L2–L5. Whatever the phrasing gains below are made of, they are not
made of a better-bound asked digit at promptlast.

## Full behaviour matrix (sealed sets, exact-match)

| set | R0 | C1 | B1 |
|---|---|---|---|
| fit | 60/60 | 59/60 | 56/60 |
| gen | 57/60 | 57/60 | 54/60 |
| phr1 | 7/60 | 7/60 | 10/60 |
| phr2 | 5/60 | 3/60 | **8/60** |
| carry | 0/60 | 0/60 | 0/60 |
| codefit | 0/15 | 0/15 | 0/15 |
| codevar | 0/16 | 0/16 | 0/16 |

Per-family movement, B1 vs C1. phr2: first_digit 0→2/10, round
0→2/10, trade 2→3/10, left_over 1→1/10, ten_more 0→0, spell 0→0.
phr1: worth 6→8/12, howmany 1→2/12, compose / expand / words 0→0.
The phrasing gains sit in the digit-locating families — the same
families the representation investigation's markers (R1) moved.
The regression is concentrated in one family: parts_missing
(fit 9→7/10, gen 5→2/6) — the family whose answer is the *other*
part of the number. Raw outputs: results/b1-*.tsv.

## Unedited samples

Phrasing-2 successes (families C1 scored 0–2 in):

- "Round 42 to the nearest ten." → `40` ✓
- "If you trade 59 ones for groups of ten, how many tens do you
  get?" → `5` ✓
- "If you trade 68 ones for groups of ten, how many tens do you
  get?" → `6` ✓
- "What is the value of the last digit of 71?" →
  `<|think|>The ones digit of 71 is 1, and its value is 1.<|answer|>1` ✓

Phrasing failures, unchanged in kind:

- "What is the value of the first digit of 24?" →
  `<|think|>Add the parts: 20 is 1, and its value is 10.<|answer|>10`
  (expected 20)
- "What number is ten less than 28?" → `<|think|>Add the parts:
  single part. The number is 20.<|answer|>20` (expected 18;
  ten_more stays 0/10)
- "Spell the number 26 in words." → `<|think|>Add the parts: single
  part. The number is 5.<|answer|>5` (expected twenty-six; spell
  stays 0/10)

The fit/gen regression, in the model's own words:

- "28 = ___ + 8. What number belongs in the blank?" → `50`
  (expected 20 — a tens value from other items, not this one)
- "21 = ___ + 1. What number belongs in the blank?" →
  `<|think|>The blank is the tens part of 51, which is 50.<|answer|>50`
  (expected 20; the trace answers a different item's question)

Carry, still absent:

- "Compute 11 + 81." → `<|think|>The number is 71 7, and its value
  is 7.<|answer|>7` (expected 92)
- "Compute 14 + 79." → `17` (expected 93)

## Verdict

In the pre-registered language:

1. **Guard failure.** The guard criterion (numlast tens ≥ 0.60 at
   ≥ 1 of L1–L3, value ≥ 0.85) is not met — B1 peaks at 0.470 in
   the window. Per the pre-registration, the burst is recorded as a
   guard failure, and the behavioural readout below is reported as
   observation, not as the arm's registered answer.
2. **The observations, stated plainly.** Behavioural transfer moved
   for the first time in the programme: phr2 3→8/60 (exactly the
   registered movement threshold) and phr1 7→10/60, in the
   digit-locating families. But fit (56/60) and gen (54/60) fell
   below the registered floors (58/55), the whole cost landing in
   parts_missing. So even taken at face value, the "B1 works"
   clause is not satisfied (its floors failed, independently of the
   guard), and the "representation-only" clause is not satisfied
   either (phr2 moved +5, outside the ±2 band, and the guard itself
   moved — downward). B1's registered outcome is therefore:
   **guard failure with directional phrasing movement** —
   phrasing transfer bought by weakening the representation it was
   meant to exploit. Judged on behavioural transfer, unfamiliar
   phrasing and independent reasoning (MISSION point 3), B1 is not
   a pass: unfamiliar phrasing improved and fit/gen reasoning
   regressed in the same step, and carry / spell / ten_more —
   composition — remain at zero.
3. **What this rules out.** Place information delivered as an
   additive input-side feature on the tied digit embeddings does
   not bind the asked digit at the decision position: promptlast
   tens decodability *fell* ~0.10 against C1 while the numlast code
   was being displaced. Input-side place availability is now ruled
   out twice over — at the number (C1: the variable exists,
   behaviour flat) and at the input (B1: the feature is given,
   the guard and the decision position both degrade).
4. **What it rules in for B2.** The representation-only consequence
   registered in advance does not trigger — its premise (guard
   intact) is false, so B2 is neither confirmed nor refuted by that
   clause. B2's column register is state-side: it does not touch
   the input embedding, so B1 does not refute it; B1 is, if
   anything, the control that isolates the input side as the wrong
   place to intervene. B2 inherits three sharpened bars from this
   arm: (i) the guard is judged in the same L1–L3 window — a
   factorisation that survives only by shifting deeper is a guard
   failure, as registered here; (ii) B2 is judged at promptlast and
   on the matrix, never on probe geometry alone (registered before
   B1 ran, confirmed by B1: probe and behaviour moved in opposite
   directions at promptlast); (iii) parts_missing is the canary —
   a B2 that wins phrasing by losing parts_missing is repeating
   B1's trade, not breaking it. The binding constraint, after C1
   and B1, is neither the variable's existence nor its input-side
   availability: it is the question-conditioned selection of which
   place to read at the decision position — the one mechanism
   neither arm has yet touched directly.
