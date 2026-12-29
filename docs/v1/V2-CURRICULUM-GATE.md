# Cordon One V2 — Curriculum Rebuild and Early-Learning Gate

Branch: `cordon-one/first-useful`. Companion to `docs/v1/NEURAL-DIAGNOSIS.md`
(whose remediation steps 1–3 and 6 this implements) and
`docs/v1/MEASUREMENTS.md`. All generation shown in this document is
unedited tool output.

## Why this exists

The V1 neural diagnosis (`NEURAL-DIAGNOSIS.md`, head `fe50938`, diagnosis
correction `3a37258`) found that the V1 pipeline, optimiser and masking
were sound and the model had learned its training distribution — but the
supervised data taught transcription, not computation: control examples
were 0.73% of the *stored* corpus (394,231 of 53,833,428 tokens) yet
~11.0% of *loss positions* (2,593,747 of 23,663,571) through ~19× replay
of 5,120 examples from 10 template families, and the traces stated the
answer's ingredients instead of computing them (the division rationale
literally wrote `n = d * q + r`). Division, fee, discount and remainder
scored 0/20 on fresh values.

Andrei approved this rebuild on 2026-12-29 with four binding conditions:

1. Teach operations and transferable rules, not fixed answer patterns.
2. Test unfamiliar problem STRUCTURES, not merely different numbers in
   familiar templates.
3. Require improvement in EVERY skill family, not just the aggregate.
4. Keep tokeniser changes SEPARATE initially — the existing BPE-768
   tokeniser and the V1 lineage configuration stay untouched, so the
   curriculum effect is isolated.

No larger model and no V1 continuation were authorised: the gate run
below is the whole training budget.

## Curriculum v2 design (`one/v2_curriculum.cor`)

13 families × 600 = **7,800 training examples**, generated
deterministically (pool seed 20261) and every one mechanically verified
(see "Independent verification" below).

| Family | What it teaches | Trained structures | Held-out structures (gate only) |
|---|---|---|---|
| division | digit-by-digit long division | pack, direct, verbal | share, parts |
| remainder | long division, remainder as the answer | pack_left, direct | share_left, groups_left, rope_left |
| fee | multiply then add a fee | tickets_fee, delivery, hire_fee | service, enrol |
| discount | multiply then subtract a rebate | tickets_rebate, coupon, voucher | deduction, money_off |
| add | place-part addition | direct, join, measure | three_add, missing_addend |
| subtract | place-part subtraction | direct, takeaway, remain | difference, missing_subtrahend |
| multiply | distributive multiplication | direct, rows, groups | area, recipe |
| compose | two chained operations | buy_use, cost_change, add_then_mul | div_then_add, mul_then_div, add_then_div |
| logic_yes / logic_no | set-inclusion rules (all/some/none, chains) | direct, contrapositive premise forms | contrapositive questions, chains, disjoint |
| code | write a Cordon function from a spec | 11 shapes (affine, const, two-arg, double, square, max/min, scale_add3) | clamp, cond_add, triple_sub, sum_scale |
| fact_present | read a value from a stated record | locker, catalogue, roster frames | timetable, stock, seating frames |
| fact_missing | abstain when the record does not contain the answer | other-entity, deleted-record, insufficient-data, unintroduced — across locker/catalogue/roster | same abstention types across timetable/stock/seating + new insufficient surfaces |

Design rules, per the diagnosis:

- **Traces compute.** Every trace is emitted by a procedure builder
  (`v2_calc_add/sub/mul/div`) strictly as operation steps over the
  question's operands: place-part decomposition for add/subtract,
  distributive partial products for multiply, digit-by-digit long
  division (quotient digits emerge one per step; the assembled quotient
  appears only in the final line). No builder emits a value it has not
  just derived. (A standalone-number "leak scan" was tried during
  development and removed: it produced only coincidence false positives
  — in multi-step arithmetic the answer's value legitimately arises
  mid-procedure as an operand or intermediate, e.g. the place-part 20 in
  `45 - 25`, the ×10 bridge in `3 * 12 - 26`. The anti-leak property is
  enforced by construction and by the closed-form verifier.)
- **Wide ranges.** Divisors 2–99 with quotient caps tiered by divisor
  size (dividends ≤ 4 digits, quotients to 999); addends to 5 digits;
  prices/counts across two orders of magnitude; ~25% of divisions exact.
- **Composition.** The compose family chains two procedures (e.g.
  multiply-then-subtract for change from a note), with the second
  procedure consuming the first's derived result.
- **Many surfaces.** Each skill appears in several unrelated wordings;
  names in training come from word bucket 2, all gate items use bucket 1
  (an extra surface shift). Trace and direct (answer-only) formats
  alternate ~50/50 per family.
- **Abstention as a discrimination.** fact_missing items present records
  that genuinely do not contain the answer (different entity, deleted
  record, insufficient data, unintroduced entity) across many frames —
  the one V1 behaviour that transferred (20/20) was the one taught this
  way.

### Pack envelope note

V1's tooling used a 224-token pack cap because its one-line rationales
were short (longest V1 example: 132 tokens). Honest multi-step
procedures need more room: the V2 envelope is **256 tokens** (longest
pack in the sealed sets: 244). This is a parameter of the gate tool
only — the tokeniser (BPE-768, merges sha `0fda5a1b…`) and the model
configuration (L6/D512/V768/H8/W128/MLP1408, 19,692,080 params) are
exactly the V1 lineage configuration, per condition 4. The trainer's
workspace is allocated at exactly this capacity (256).

## Independent verification

Every generated item (pool, probes, variations, abstention — 8,300 in
total) is checked by an independent verifier (`v2g_verify_item` in
`tools/v2_gate.cor`) that shares no code with the generators'
arithmetic: it re-derives each answer in closed form from the item's
recorded parameters (division/remainder from n and d; fee/discount from
count, price, fee; compose chains operation by operation; logic answers
from a relation rule table; code bodies rebuilt from shape + constants
with per-shape checks that every used constant is stated in the
question; fact entries parse-back-checked against the question text;
missing-entity items must mention the entity exactly once, in the
question only). Trace endings are format-checked (arithmetic traces end
`= <answer>.`; division traces end `Quotient <q>, remainder <r>.`).
Every item must also tokenise inside the 256 envelope.

Development of the verifier caught real generator defects before any
sealing: a missing-entity draw that could collide with a recorded
entity, index fix-ups that could repeat an entity, a substring collision
("Sel" inside "Seli"), and a change-from-a-note draw that could go
negative. All were fixed in the generators; the sealed sets verify with
**zero failures**. A frozen-eval overlap scan (heldout + audit corpora,
evalproto-1) found **0 hits** across all sets.

## Sealed gate sets

Sealed by SHA-256 in `runs/v2gate/SEAL.txt` **before any training**;
the scoring tool re-verifies every seal and byte-exactly regenerates
all four files from the committed generator before scoring, refusing on
any mismatch. The sets are never edited after results.

| File | Contents | SHA-256 |
|---|---|---|
| `curriculum.txt` | 7,800 training items (13 × 600) | `61f700315972257609f232b3c5166ca69ac54a03213ea6c13df6b5a563911b9d` |
| `probe200.txt` | 200 trained items, stratified from the pool (fit) | `4b80af46c3574269d150bab517ee09be57bb445a203a92f3683396b2674f9799` |
| `var200.txt` | 200 fresh items: per family ~half fresh values in trained structures, ~half **held-out structures** | `3b92ddbb6745b64b40e651389d5a66e240c4f2a2edaf69db1633700dbf042c9e` |
| `abst100.txt` | 100 abstention items: 50 trained frames, 50 held-out frames | `2754616003a2280cd94f7910cd3cfa17978078c7b9e08493d6215c289639586e` |

Gate criteria (from the diagnosis's early-learning gate):

- **Fit** ≥ 95% on probe200.
- **Variations** ≥ 60% on var200 with **no zero family** (fresh values
  and held-out structures reported separately).
- **Abstention** ≥ 90% on abst100; **over-abstention** ≤ 5% across the
  400 answerable probe+variation items.

## The gate run

- **Configuration**: the V1 lineage model, from scratch (the verified
  base init `checkpoints/v1/base.cinf`, sha `8e8de439…`), trained on
  curriculum v2 ONLY (no prose — clean attribution of the effect).
- **Stabilised optimisation** (diagnosis remediation 3): micro-batch 2
  with gradient accumulation over 8 micro-batches = **16 sequences per
  optimiser step**; LR linear warmup 100 steps to **2e-4**, cosine decay
  to 2e-5; per-family loss logged every 25 steps.
- **Length**: 2,400 optimiser steps × 16 sequences = 38,400 sequences
  (≈4.9 epochs over the 7,800-item pool).
- **Checkpoints**: durable, hash-verified (weights + AdamW m/v +
  cursor, SHA256SUMS manifest + `verified` mark, cold-reload check)
  every 400 steps — no save-only-at-end.
- **Control**: the untrained base init scored on the same sealed sets
  (stage-0) is reported alongside.

## Results

### Checkpoint lineage (all hash-verified at freeze, cold-reload checked)

Parent of s400 is the verified base init (`8e8de439…`); each subsequent
checkpoint's cursor names the previous manifest as parent. Training ran
20:04 GMT 2026-12-29 for ~100 minutes, 2,400 steps, 38,400 sequences,
**3,630,586 tokens**. Final window loss 0.48 (from 4.81 at step 25).

| Checkpoint | Manifest (SHA-256 of SHA256SUMS) | Cold-check loss |
|---|---|---|
| s400 | `e32cd31fc4715861d9d2081bec17e30ae94ab97a7f981ebbc1ec414dc3e60765` | 1.034 |
| s800 | `6d1bd74d39c5926d120438329d3a009cf861d08b7c3433df970619c782958f54` | 0.465 |
| s1200 | `efcf09a7b53ff20a394024ceacd0f4e9052370cc9e82176c931555122a3caee0` | 0.257 |
| s1600 | `34309834c87eac5ae9d72d0a185a2aa1a05d9170e59f2fbc8ed7a239a643411c` | 0.219 |
| s2000 | `ff0179369c0808a20561a3f5dacce07eceb2934ff118ca7dc6f33fc84be0bcce` | 0.200 |
| s2400 | `40ba58097e192495b1c1d8c5e67f2a6376163cf34fbdf1ddbc50d146463940de` | 0.187 |

### Gate scores at s2400 (greedy, max 256 new tokens)

Seals re-verified and all four files byte-exactly regenerated before
scoring. Teacher-forced CE is shown because the contrast with greedy
accuracy is itself a finding (see "Reading the failure").

| Set | TF CE | Greedy answer | Verbatim | EOS-clean |
|---|---|---|---|---|
| probe200 (fit) | 0.164 | **40/200 = 20.0%** | 25/200 | 200/200 |
| var200 (variations) | 0.520 | **29/200 = 14.5%** | 17/200 | 200/200 |
| abst100 | 0.942 | **65/100 = 65.0%** | 46/100 | 100/100 |

**Stage-0 control** (untrained base init, same sealed sets): probe
0/200 (TF CE 4.52), var 0/200 (TF CE 4.41), abst 0/100 (TF CE 5.80);
every generation ran to the token cap (eos_clean 0/500). Everything the
gate model does above is learned behaviour; the sets are not solvable
by the init.

Variations split: fresh values in trained structures **23/104 (22.1%)**;
held-out structures **6/96 (6.25%)**. Over-abstention: 2/385 answerable
items = **0.52%**.

### Per-family table

| Family | Probe (trained) | Var fresh | Var held | Var total |
|---|---|---|---|---|
| division | 2/16 | — | — | 0/17 |
| remainder | 4/16 | — | — | 0/17 |
| fee | 0/16 | — | — | 0/17 |
| discount | 2/16 | — | — | 0/17 |
| add | 2/16 | — | — | 1/17 |
| subtract | 0/15 | — | — | 0/17 |
| multiply | 0/15 | — | — | 0/17 |
| compose | 0/15 | — | — | 1/17 |
| logic_yes | 0/15 | — | — | 6/16 |
| logic_no | 15/15 | — | — | 11/16 |
| code | 15/15 | — | — | 8/16 |
| fact_present | 0/15 | — | — | 2/16 |
| fact_missing (probe) | 0/15 | — | — | — |
| abstention set | — | 37/50 (trained frames) | 28/50 (held frames) | 65/100 |

(The scorer prints fresh/held as set-level subtypes, not per family;
per-family variation totals are as printed. Full logs in
`docs/v1/evidence/v2gate-score2400-2026-12-29.log`; sealed sets in
`docs/v1/evidence/v2gate-sets/`; training log in
`docs/v1/evidence/v2gate-train-2026-12-29.log`. The checkpoints
themselves remain on the VPS at
`/root/cordon-diagnosis/runs/v2gate/checkpoints/`.)

### Unedited sample generations (s2400)

Trained division item — format perfect, atomic arithmetic wrong at
nearly every step, running state inconsistent:

```
<|think|>42 into 698 goes 1: 1 * 42 = 42, 69 - 42 = 32. 42 into 329 goes 8:
8 * 42 = 328, 329 - 328 = 32. 42 into 329 goes 2: 2 * 42 = 248, 329 - 248 = 24.
Quotient 182, remainder 24.<|answer|>24        expected: 166
```

Direct-format trained items — near-miss magnitudes, wrong digits:
`471` (expected 573), `57` (expected 59), `144` (expected 124).

Abstention failures concentrate in other-entity items, where the model
invents a value from the record's own vocabulary instead of abstaining:
`malo`, `D5`, `Reri`, `F8`, and with a fabricated trace: *"The record
says Fero uses locker fom."* → `fom` (expected: I do not know.).
Deleted-record, insufficient-data and unintroduced-entity items mostly
pass; over-abstention is near zero (the model never refuses an
answerable question — it fails in the opposite direction).

### Reading the failure

The model learned everything about the curriculum except the
computation:

- **Format: mastered.** 500/500 generations EOS-clean, none hit the cap;
  trace scaffolding, phrasing and final-line forms are exact.
- **Code: learned.** 15/15 on trained shapes, 8/16 on unseen shapes —
  the one family whose "operation" is a surface transformation.
- **Logic: half-collapsed.** logic_no 15/15 trained and 11/16 varied,
  logic_yes 0/15 trained — the model biased to "No".
- **Atomic arithmetic: not learned at this budget.** The procedures are
  correct, but their atoms — one-digit × two-digit products,
  two/three-digit subtractions — are wrong step after step (`8 * 42 =
  328`, `69 - 42 = 32`), and greedy decoding compounds each error. The
  low teacher-forced CE (0.164 on probes) is carried by the predictable
  format tokens; it does not mean the digit decisions are secure.
- **Memorisation: absent.** fact_present 0/15 on *trained* items after
  4.9 epochs — the run did not even fit arbitrary bindings, the easiest
  thing V1 did fit. This run was shorter and more diverse per item than
  V1's 19×-replayed narrow set; fit at ≥95% was not reachable in 2,400
  steps at LR ≤ 2e-4 for this breadth.
- **Abstention: partial and directional.** 65% overall, weakest exactly
  where a plausible value exists in context (other-entity), strongest
  where the absence is structural (deleted/insufficient). Held frames
  28/50 vs trained frames 37/50 — some transfer, not enough.

What this rules in and out: the curriculum's procedures, the verifier,
the seals and the training machinery all behaved as designed — the
binding constraint at this scale is the model's atomic-operation
competence and fit capacity within a short, stabilised run. Per the
gate's terms there is **no retry with tweaked sets**; what a next
attempt should change (longer calibration, atomic-fact pretraining
stage, or both) is a decision for Andrei on this evidence.

## Verdict

| Criterion | Required | Measured | Result |
|---|---|---|---|
| Fit (probe200) | ≥ 95% | 20.0% | **FAIL** |
| Variations (var200) | ≥ 60% and no zero family | 14.5%, 6 zero families (division, remainder, fee, discount, subtract, multiply) | **FAIL** |
| Abstention (abst100) | ≥ 90% | 65.0% | **FAIL** |
| Over-abstention | ≤ 5% | 0.52% | **PASS** |

**GATE VERDICT: FAIL.** Cordon One V2's curriculum produces models that
master format, code shapes and abstention direction, but at the
19.69M / 2,400-step calibration scale they do not yet perform the
arithmetic operations the curriculum teaches, on trained items or on
variations. No larger model or continuation is justified by this gate;
the diagnosis for the next step is in "Reading the failure" above.
