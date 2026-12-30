# Representation Investigation — Cordon One

**Status: OPENED 2026-12-30 by the atomic programme's stop rule.**
This document is the single protocol for the investigation. It merges
the two designs that called for it — ATOMIC-COMPETENCE.md §5 (arms
R1–R5) and the Mind track's REPRESENTATION-EXPERIMENTS.md (arms R0–R4)
with NEURON-PROBES.md (the mechanism evidence) — into one arm set, one
protocol, and one decision rule stated in advance. Where the two
designs used the same labels for different things, §3 reconciles them;
the Mind numbering (R0–R4) is canonical from here.

Governing decision (Andrei, 2026-12-29 21:54): if the atomic curriculum
fails again under a reasonable budget, **stop changing datasets** and
investigate number representation and architecture. That condition has
fired. Nothing in this investigation is a curriculum change: an arm
changes NOTATION only — the item pool, the procedures, the budgets and
the probe sets are identical across arms. No result here reopens
dataset work without a new decision from Andrei.

## 1. Why this investigation exists

The atomic programme's final record (ATOMIC-COMPETENCE.md §3.1,
commit 6f0dc34): three bursts from the canonical head s2400 taught
place value L1 over operands to the perfection bar and could not make
it survive rewording.

| Axis (bar) | a1 | a2 | a3 (Forge) |
|---|---|---|---|
| Fit (≥95%) | 59/60 | **60/60** | **60/60** |
| Unseen operands (≥95%) | 54/60 | **58/60** | 56/60 |
| Phrasing probe 1 (≥90%) | 6/60 | 10/60 | 38/60 |
| Phrasing probe 2, unfamiliar (≥90%) | — | 11/60 | 23/60 |
| Code (fit / unseen / full) | 13/15, 8/16, 21/31 | 13/15, 8/16, 21/31 | **15/15**, 7/16, **22/31** |

The pattern is the finding: transfer follows **procedural similarity
to a trained family**, not the abstract operation — trade-for-tens (a
rewording of a trained procedure) 10/10, while never-trained
sub-procedures of the same operation (ten-more, spell) sit at 0/10.
A model that has the operation over operands but cannot recognise it
under new wording has a representation problem, not a data-volume
problem. This investigation finds out which representation property
binds — or rules notation out and moves to state capacity.

## 2. Resolved by evidence — no arm required

Two of the atomic §5 arms are already answered by measurement
(NEURON-PROBES.md §1, `mind_probe toknum`):

- **Atomic R1 (tokenisation audit of BPE-768): RESOLVED.** The vocab
  is 256 byte tokens + 512 merges; the ONLY all-digit tokens are the
  ten single bytes '0'..'9'. **There are no multi-digit tokens.** The
  merges are English fragments ('er', ' the ', ': ', 'what '). A
  number tokenises identically in every wording because it is never
  merged at all.
- **Atomic R2 (digit-per-token control): ANSWERED BY THE SAME
  EVIDENCE.** Digit-per-token is already the serving representation;
  the naive "BPE vs digit-per-token" experiment is moot. Arm R0 below
  IS that control. The burden of place value falls entirely on
  sequence position and the network's state: the model sees '9' then
  '5' and must itself maintain which is tens.

## 3. Canonical arms and the numbering reconciliation

All arms transform ONE underlying item pool at text level; the only
variable is how numbers render.

| Arm | Rendering | Atomic §5 origin |
|---|---|---|
| **R0 — control** | Plain digits, most-significant first, variable length, no markers. The current representation. | = atomic R2's control (already the serving encoding) |
| **R1 — explicit place markers** | Every digit carries its place: 95 → `9t5o`, 328 → `3h2t8o` (h/t/o = hundreds/tens/ones; a 4th digit takes `T`), applied to every digit run in prompts, think-traces and answers. | atomic R3 (explicit scaffold, marker form) |
| **R2 — least-significant-first traces** | Prompts and answers stay natural; digit runs inside think-traces render ones-first (computation order). | new in the Mind design |
| **R3 — fixed-width padding** | Every digit run zero-padded to width 3 (95 → `095`): places align by absolute string position. | atomic R3 (explicit scaffold, positional form) |
| **R4 — number-aware BPE** | Merges that include digit pairs/triples. **Design only**: the vocabulary is pinned by checkpoint lineage; changing it is an architecture decision for the next from-scratch config, informed by R0–R3, never a burst arm. | — |

Atomic R4 (positional representation) is not a burst arm either: it
is the neuron-probe line — WS1 measured it on pv-l1-a1, and §7 extends
the same measurement to this investigation's R1 checkpoint. Atomic R5
(capacity) is the phase this investigation hands over to if the
decision rule (§6) rules notation out; its design sketch is §8.

Transform discipline (all arms): the transform is a **bijection on
digit runs** applied uniformly to the prompt, completion and expected
fields of every row; row count and the params key (field 7) are
unchanged, so item identity across arms is provable, not asserted.
One recorded artefact of the bijection: in R1 a lone digit takes the
ones marker (the tens digit of 40 is answered `4o`), uniformly in
training and probing — the arm's internal consistency is what is under
test, not the marker's semantics.

## 4. The mechanism evidence the arms must answer

NEURON-PROBES.md (WS1, s2400 vs pv-l1-a1, controlled grid of all 90
two-digit numbers × 3 trained formats, teacher-forced):

- After the burst, 90-way VALUE is decodable at the number's last
  digit position at 0.89–0.98 (from ~0 in the base) — but the **tens
  marginal is unmoved (0.20–0.28, chance 0.111)** while ones sits at
  1.000 (it is the current token). The learned code is an entangled
  **(tens, ones) PAIR CODE**, not a factorised place code: there is no
  reusable tens variable in the residual stream for a new context to
  read.
- No place neurons appeared: single-unit tens selectivity FELL
  (max F 53 → 25) while population decodability rose; ones information
  became fully distributed (~512/512 units).
- The readout at the answer position is **format-conditioned**:
  near-perfect per format, ~0.50 pooled — the geometry is bound to
  format, which is the internal mirror of the phrasing failure.

**Falsifiable prediction (WS1):** if notation is the binding
constraint, R1's explicit markers should produce a measurably
different internal geometry — a factorised tens readout at the
number's last position. If R1 also yields a pair code (tens marginal
still ~0.2–0.3), the constraint is architectural/objective, not
notational. §7 tests this on the R1 checkpoint.

## 5. Protocol — identical across arms

- **Base:** s2400 (V2 gate checkpoint) for every arm. Its model.cinf
  sha256 begins `b39eff3e…`; hash-verified before each burst.
- **Item pool:** the 180 pv rows of the a1 mix
  (`runs/atomic/mixes/mix-pv-l1-a1.tsv`, kind `pv`) — the same items,
  the same traces, rendered per arm. Pure single-purpose mixes: **no
  code replay, no maintenance rows** — representation is the only
  difference from arm to arm (this is the Mind design's protocol; the
  atomic mixes' replay rows are deliberately absent, and §6's code
  axis is therefore a spot-check readout, not a gate).
- **Burst:** 800 steps, LR 1.5e-4, seed 501001, grad-accum 16 — the
  a1 configuration exactly (`ace-model burst <s2400> <mix> <out> 800
  0.00015 501001 2400`). One burst at a time, in clean box windows,
  under `modula-agent-run`. Durable, hash-verified checkpoint per arm
  under `runs/repr/ckpt/`.
- **Lineage:** every checkpoint is **EXPERIMENTAL**. The canonical
  lineage does not move; s2400 stands. No arm's output parents
  anything.
- **Contamination:** transforms re-render the atomic programme's own
  sealed sets; nothing is re-sampled and no probe item enters any
  training pool (the fit set is the atomic fit set — a trained-items
  measure by design, exactly as in the atomic protocol). The
  ace_diff discipline against the sealed certification sets is
  unchanged.

## 6. Measurement — the full matrix, and the decision rule

Every arm is scored on the SAME sealed sets, each rendered in the
arm's own notation (identical underlying items, identical params
keys), with the standard ACE probe, reported per-structure as well as
in total:

| Axis | Set | n |
|---|---|---|
| Fit | atomic fit-pv-l1 | 60 |
| Unseen operands | atomic gen-pv-l1 | 60 |
| Phrasing 1 (trained-family breadth) | atomic phrasing-pv-l1 | 60 |
| Phrasing 2 (genuinely unfamiliar) | atomic phrasing2-pv-l1 | 60 |
| Code retention (spot-check, original rendering) | gate code-fit / code-var | 15 / 16 |
| Carry spot-probe (arm rendering) | atomic gen-carry-l1 | 60 |

The atomic full-matrix bars (fit ≥ 95%, gen ≥ 95%, phrasing ≥ 90% on
both probes) are recorded against every arm for reference — an arm
*completes the matrix* only at those bars. The investigation's own
verdict is comparative, and is stated here, in advance:

> **Decision rule.** An arm is a **representation lever** iff it beats
> R0 by **≥ 15 points** on unseen operands OR on either phrasing axis,
> without collapsing elsewhere (fit within 5 points of R0; the carry
> spot-probe not below R0's). If the best arm gains < 15 points on
> every axis, text-level notation is **not** the binding constraint
> and the investigation moves to state capacity and architecture
> (§8). If an arm is a lever, the finding — not a new dataset — goes
> to Andrei as the input to the next decision; R3 then discriminates
> *which* property did the work (explicit place features vs
> positional alignment), and §7's probes test whether the internal
> geometry factorised.

**Run order:** R0 → R1 → R3 → R2. R3 precedes R2 because it
discriminates the two competing explanations of any R1 result
(explicitness vs alignment). R2 runs last: its mechanism (trace
computation order) reads out mainly on carry, a family the stopped
ladder never reached; it completes the notation map without gating
the verdict.

## 7. Neuron-probe follow-up (on the R1 checkpoint)

Re-run the WS1 method (`tools/mind/mind_probe.cor` actdump + the
Mind analysis) on the R1 checkpoint, on the same controlled grid
(90 two-digit numbers × the 3 trained formats) rendered in R1
notation. Readouts, compared like-for-like against the a1 numbers in
§4: value decodability at the number's last position; **the tens
marginal at that position (the factorisation test)**; per-unit tens
selectivity; per-format vs pooled readout at the answer position.
The prediction under test is §4's: tens marginal rises well clear of
0.20–0.28 iff notation was the binding constraint.

## 8. The next phase, if notation is ruled out (design sketch)

Entered only on the decision rule's verdict; designed here so the
handoff is a document, not a discussion.

- **Capacity at the margin (atomic R5):** the identical R0 pool and
  protocol at config-margin variations (depth and width perturbed one
  at a time from the 19.69M config), measuring the same full matrix.
  If cross-wording binding is a state-capacity limit, capacity moves
  what notation did not; if it does not, the limit is in the
  objective/architecture, and the evidence will say so.
- **State-tracking probes:** whether ANY layer, under ANY notation,
  carries a tens variable a fresh context can read — the probe line
  extended from WS1, including a nonlinear readout control (WS1's
  stated limit: nearest-centroid failure does not prove absence).
- **Objective-level options** (architecture, not data): training
  signals that reward format-invariant codes — recorded here as a
  direction for Andrei's decision, not as authorised work.

## 9. Results

All arms ran the §5 protocol exactly: s2400 base, the 180-item pv
pool, 800 steps, LR 1.5e-4, seed 501001. Scoring was validated before
the first arm by re-probing pv-l1-a1 on the fit set through this
pipeline, reproducing the atomic programme's recorded 59/60 exactly.
Every checkpoint is EXPERIMENTAL; the canonical lineage never moved.

| Axis (atomic bar) | R0 control | R1 markers | R3 padding | R2 LSD traces |
|---|---|---|---|---|
| Fit (≥95%) | 60/60 | 60/60 | 60/60 | 60/60 |
| Unseen operands (≥95%) | 57/60 | 57/60 | **59/60** | 58/60 |
| Phrasing 1 (≥90%) | 7/60 | 8/60 | 7/60 | 5/60 |
| Phrasing 2, unfamiliar (≥90%) | 5/60 | **16/60** | 13/60 | 9/60 |
| Carry spot-probe | 0/60 | 0/60 | 0/60 | 0/60 |
| Code spot-check (fit/var) | 0/15, 0/16 | 0/15, 0/16 | 0/15, 0/16 | 0/15, 0/16 |

Checkpoint manifests: R0 `c2a8215c…` (cold loss 0.00032), R1
`60c69e81…` (0.00013), R3 `cc9b4803…` (0.00036), R2 `bc5d56a1…`
(0.00005).

### 9.1 The control is honest

R0 — the pure pv pool with no replay — reproduces the a1 profile
closely (a1, with code replay and maintenance rows: fit 59/60, gen
54/60, phr1 6/60). Pure training is slightly stronger on operands
(57/60) and identically weak on phrasing (7/60, 5/60). The arms are
therefore compared against a control that measures the same model
the atomic programme measured, with notation as the only difference.

Two protocol constants, recorded so they are not misread as arm
effects: **code is 0/15 and 0/16 in every arm** — 800 steps of pure
place value at this LR erase the gate-era code behaviour entirely
(a1, with mandatory replay, held 13/15). This independently confirms
the atomic programme's replay rule from the other side, and it is a
property of the shared protocol, not of any notation. **Carry is
0/60 in every arm** — the s2400 base level; no notation created
carry ability from a pv-only pool, and the decision rule's carry
guard (no arm below R0) is satisfied trivially throughout.

### 9.2 R1 — explicit markers are a lever, on one axis

R1 vs R0: fit identical, **unseen operands item-identical** (55 items
correct in both, 2 flips each way, per-structure fractions equal to
the third decimal) — and **phrasing probe 2 up 5/60 → 16/60
(+18.3 points)**, while probe 1 is flat (7 → 8/60).

Per family (probe 2, /10): trade 2→5, left_over 2→6, round 1→3,
first_digit 0→2 — every gain in a family whose procedure decomposes
into *locating a digit by its place*. The two families that require
a NEW sub-procedure built from place value stayed at zero under
markers exactly as under plain digits: **ten_more 0/10, spell 0/10**.
Probe 1's families (linguistically novel surfaces over simple
procedures) did not move: worth 4→5, how-many 2→3, compose 1→0,
expand 0, words 0 (of 12).

Unedited R1 outputs show both halves. Success, left_over: *"The
blank is the ones part of 5t8o, which is 8o."* — the unfamiliar
wording mapped onto the trained parts procedure, the marked place
making the lookup reliable. Failure, ten_more: *"Add the parts:
2t0o + 8o = 2t8o.. The number is 2t8o."* — the model reaches for the
nearest trained procedure and assembles parts that were never asked
for; the markers are read fluently and the operation is still not
there to be composed.

**By the decision rule stated in §6, R1 is a representation lever**:
≥15 points on a phrasing axis, fit non-inferior, carry non-inferior.
The lever is specific, and its specificity is the information:
explicit place features help the model FIND a place inside an
unfamiliar procedure; they do not give it the operation as a
composable object, and they do nothing for novel language surfaces.

### 9.3 R3 — alignment captures most of it, and pays its own tax

R3 vs R0: **gen 59/60 — the best operand score of any arm**
(parts_missing 6/6, the a1-era residual weakness gone; digit_at and
digit_value perfect), phrasing probe 2 up 5 → 13/60 (+13.3 points,
below the 15-point lever threshold), probe 1 flat (7/60).

Per family (probe 2): left_over 7/10 — the best single-family score
of any arm — trade 3/10, round 3/10, **first_digit 0/10** (R1: 2/10;
the leading zero occupies the hundreds slot and the "first digit"
of `095` is genuinely ambiguous in the padded surface — alignment's
own tax, paid in exactly the family that reads from the left),
ten_more and spell again 0/10.

Read against R1: positional alignment supplies most of the
unfamiliar-procedure gain; explicit labels add the remainder and
avoid the left-edge ambiguity. The shared active ingredient is
**place addressability** — a fixed, findable location for each
digit's place — not the marker alphabet itself.

### 9.4 R2 — trace computation order is inert here

R2 (digits reversed inside think-traces only; prompts and answers
natural) vs R0: fit 60/60, gen 58/60 (assemble, digit_at and
digit_value all perfect; parts_missing 4/6), phrasing probe 2 up
5 → 9/60 (+6.7 points — below the lever threshold), **probe 1 down
7 → 5/60** (only the worth family survives at all, 5/12; how-many
and compose fall to zero). Probe 2 per family: trade 4/10,
left_over 3/10, first_digit 1/10, round 1/10, ten_more and spell 0.

Not a lever, and slightly worse than control on the trained-family
phrasing axis. The arm's hypothesised mechanism — aligning trace
order with carry/borrow propagation — reads out on carry, a family
this pv-only pool never trains (carry spot-probe 0/60, as in every
arm); on place value itself, computation order in traces is not
the binding constraint. The notation map is complete: of the three
renderings tested against the control, exactly one crosses the
pre-stated threshold, and it is the one that makes place an
explicit, addressable feature of the surface.

### 9.5 The neuron-probe follow-up — the prediction failed as stated

WS1's falsifiable prediction (§4): if notation is the binding
constraint, R1's markers should produce a factorised tens readout at
the number's last position. Measured on the R1 checkpoint with the
identical method and grid (270 items, R1 rendering, skipped=0):

| numlast, xin | pv-l1-a1 | R1 |
|---|---|---|
| value decodability (L1–L3) | 0.89–0.98 | **0.000 at every layer** |
| tens marginal | 0.20–0.28 | 0.17–0.20 — unmoved |
| ones | 1.000 | 0.42–0.49 |
| tens-selective units (F>10) | 3–13/layer | 2–9/layer |

The pair code did not factorise — **it dissolved**. At the end of
the marked span the residual stream carries no linearly decodable
value code at all; the tens marginal did not rise. What the markers
changed is WHERE the readout happens: at the answer-decision
position (promptlast, xin L2–L5) R1's tens decodability is
0.61–0.66, in the same band as a1's pooled readout — consistent
with an **address-and-read mechanism**: the digits stay at their
labelled positions and are queried when the answer is formed,
instead of being compressed into a place variable at the number.
That mechanism predicts the behavioural pattern exactly — gains
where a procedure is a place lookup (trade, left_over), nothing
where a variable must be carried into a new operation (ten_more).

Caveats, stated with the result: nearest-centroid is a weak probe
(absence of linear decodability is not absence of information);
the numlast token itself differs across arms (the `o` marker vs the
ones digit — R1's L0 row is trivially empty for that reason, but
L1–L5 were free to consolidate a code and did not); one burst, one
seed, n=270, as in WS1.

### 9.6 Verdict — two-sided, per the pre-stated rule

1. **A representation lever exists and is identified.** Explicit
   place markers cross the §6 threshold (+18.3 on genuinely
   unfamiliar phrasing), and R3 shows most of the effect is place
   addressability, with explicit labels adding the rest. Notation
   is A binding constraint — on unfamiliar-procedure transfer.
2. **Notation is not THE binding constraint on the full matrix.**
   The best arm reaches 27% on the axis it improved; probe 1 does
   not move under any notation; the composition sub-procedures
   (ten_more, spell) are at zero under every rendering; and the
   internal measurement shows why: no notation produced a
   composable place variable. The model can be given addressable
   places and still not form the object that composition needs.
3. **Therefore both branches of §6 fire.** The R1 finding goes to
   Andrei as a decision input (a notation with a measured +18-point
   effect on unfamiliar-procedure transfer is a real asset — for
   the next from-scratch configuration, R4's number-aware design,
   and any future curriculum decision he reopens). AND the
   investigation hands over to the §8 phase — state capacity and
   architecture — whose first exhibit is now precise: *addressable
   places, no place variable; lookup without composition.* Whether
   that is a capacity limit (§8's margin test) or an objective
   limit is the next experiment, and it is an architecture
   question, not a dataset question. No dataset work reopens on
   this evidence alone.

## 10. Budget accounting

Four bursts from the canonical head (800 steps each at 16
sequences/step, LR 1.5e-4, seed 501001): R0 651,101 tokens; R1
709,328 tokens; R3 717,150 tokens; R2 651,101 tokens — each
inside the V2 gate run's class and far below any scale run. Full
matrix judging after every arm (240 sealed pv items + 60 carry +
31 code per checkpoint), one actdump (270 items) plus analysis on
the R1 checkpoint, and one validation re-probe (a1 fit, 59/60
reproduced). Wall-clock was again contention-dominated (shared box,
load 3–15 across the runs); step and token counts are the auditable
budget numbers. All checkpoints preserved under `runs/repr/ckpt/`,
all EXPERIMENTAL; the canonical lineage stands at s2400.
