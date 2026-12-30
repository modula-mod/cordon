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

## Headline: the WS1 neuron probe

TBD after scoring.

## Full behaviour matrix (sealed sets, exact-match)

TBD after scoring.

## Verdict

TBD, in the pre-registered language above.
