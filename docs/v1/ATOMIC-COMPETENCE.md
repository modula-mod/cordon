# Atomic Competence Programme — Cordon One

**Governed by Andrei's decision, 2026-12-29 21:54 GMT.** The V2 curriculum
gate FAILED (docs/v1/V2-CURRICULUM-GATE.md, commit c2b4d76): fit 20.0%,
variations 14.5% with six zero families, abstention 65.0%. Format was
mastered (500/500 EOS-clean) and code transferred (15/15 trained, 8/16
unseen shapes), but atomic arithmetic inside traces was wrong step after
step (`8 * 42 = 328`, `69 - 42 = 32`). This programme is the ordered
response: teach the operations, not the answers.

**AKI note (product context).** Exact arithmetic remains available through
AKI execution in the actual product. This programme is about the model's
own neural competence — whether Cordon can itself carry out digit-level
procedures — not about the product's ability to answer arithmetic
questions, which AKI already covers.

## 1. Design (committed before any training; the bars below are pre-stated)

### 1.1 Operations, not answers

Cordon must not memorise thousands of multiplication answers. It learns
reusable operations — the algorithms over digits — from which the four
operations are built. Every curriculum item is a worked digit-level
procedure (column narration in the house think/answer format), generated
procedurally and verified by an independent closed-form recomputation plus
an audit of every equation stated in the trace
(`tools/atomic/atomic_gen.py`). Roughly half of each pool is traced, half
direct-answer, matching the house style the gate run proved the model can
format.

| Operation | L1 | L2 | L3 |
|---|---|---|---|
| pv — place value | 2-digit decompose / digit value / expand | 3-digit | 4–5-digit |
| cmp — comparison | 2-digit, shared-prefix chains | 3-digit | 4-digit + equality traps |
| carry — addition | ≤1 carry, 2d+2d | multi-carry, 3d+2d | 3–4-digit, cascades |
| borrow — subtraction | single borrow, 2d−2d | 3d−2d | borrow across zero, double borrows |
| muld — multiplication | 2d×1d distributive (≤10% pure table atoms) | 3d×1d | 2d×2d partial products |
| chain — composition | two-step chains of atoms | long division assembled from atoms | — (2 levels) |

The 81-fact times table appears only as the atom inside the distributive
procedure (≤10% of muld L1) — it is the operation's atom, not an answer
table. Light word skins appear at L2+; training names and generalisation
names are disjoint pools.

### 1.2 Micro-gates — sealed before training, bars stated in advance

For every (operation, level): a fit set of 60 items sampled from the stage
pool and a generalisation set of 60 items drawn from a fresh seed with
operand-disjoint parameters (excluded by params key, not by hope). Sets
are sealed (sha256) before the stage trains and contamination-diffed
against the V2 gate sets and the sealed certification forms via ACE's
`ace_diff` before every burst. The diff applies to the programme's NEW
atomic content. The code-maintenance rows in each mix are the gate's own
training rows reused verbatim (provenance asserted row-by-row in the
driver): their structure ids overlap the gate's code eval rows because
the gate itself trained and tested those structures, so the code probes
here are regression measurements under the gate's own protocol — never
fresh generalisation claims.

- **Advance bar: fit ≥ 95% AND generalisation ≥ 90%.** Fit alone is never
  competence; unseen-operand generalisation is the only currency.
  *(Raised by Andrei's cumulative-mastery ruling, 2026-12-29 23:03: the
  generalisation bar is now ≥ 95% — see §1.5.)*
- **Code preservation bar (every stage): code-fit ≥ 13/15 and code-var
  ≥ 6/16** (gate baseline 15/15, 8/16), measured on slices of the gate's
  own sealed code rows.
- **Regression flag:** any previously mastered operation/level scoring
  generalisation < 80% at a later stage is flagged in this document.
- **Stress rule:** a failed level gets exactly one stress burst (more
  steps, lower LR, less maintenance dilution), launched from the
  canonical head (the last approved checkpoint). Failed attempts never
  become parents (see §1.4).
- **Programme stop rule (Andrei's):** if pv, carry, borrow or muld fails
  at L1 or L2 after its stress burst, or the budget is exhausted before
  chain, the programme STOPS changing datasets. The deliverable then
  becomes the number-representation and architecture investigation
  (§5 placeholder), designed as measured experiments.

### 1.3 Mix and budget

Each stage mix: 70% current operation/level pool, 20% maintenance drawn
from previously mastered pools, 10% code maintenance drawn from the gate
run's own code training rows. Training uses ACE's `burst` primitive
(verified checkpoints, Adam state carried, LR capped at 2e-4, durable
manifest + lineage cursor per burst). Attempt 1: 800 steps at LR 1.5e-4;
stress: 1,000 steps at LR 1e-4; 16 sequences/step — about 1.15M tokens
per burst, inside the gate run's class (2,400 steps / 3.63M tokens) per
run and far below any scale run. Lineage root: the V2 gate checkpoint
s2400 (hash-verified). No 60M-token run. No scale run of any kind.

### 1.4 Lineage rule (Andrei, corrected 2026-12-29 22:15)

Every burst checkpoint is **EXPERIMENTAL by default** — kept, labelled,
fully evidenced, and never a parent. "No regression" is not advancement:
a candidate that scores the same before and after a burst has earned
nothing by merely not regressing. (The ACE proof-of-loop made this
concrete: 2/240 → 2/240 across a burst whose fitted-mix loss fell
1.53 → 0.20 — fit without learning, exposed early by the instrument
instead of after a long run. The ACE iteration checkpoint `f7d360c8` is
accordingly classified **EXPERIMENTAL, not canonical**.)

The canonical lineage advances only when **both** hold:

1. **Demonstrated improvement** — the candidate passes both micro-gate
   bars (fit ≥ 95%, generalisation ≥ 90%) **and** its unseen-operand
   generalisation beats the parent head's score on the same sealed set
   by at least 10 points; and
2. **Approval** — an explicit, recorded approval (the driver's
   `approve` command, run as a governed act with the approver named).

Advancement is never an automatic loop outcome: when a candidate earns
eligibility, the driver stops and waits with the candidate labelled
EXPERIMENTAL and `pending_approval` recorded in the run state.
Quarantine is reserved for regressions — a candidate that breaks the
code-preservation bar or a previously mastered level's regression bar
is quarantined, as before. A non-regressing failure stays experimental:
kept and evidenced, parent to nothing.

### 1.5 Cumulative mastery (Andrei, 2026-12-29 23:03)

The milestone is not "carrying learned" — it is "carrying learned
WITHOUT losing place value, then borrowing without losing either."
Composition is the claim, not a sequence of isolated wins.

- **Retention matrix.** After every stage, ALL previously mastered
  operations are re-probed (unseen operands + phrasing variants where
  they exist + code) and the full matrix is reported in the stage
  report. The driver runs this sweep on the canonical head before any
  new stage and logs it (`retention_log` in the run state).
- **Replay before advance.** Every mix already carries replay of
  previously attempted/mastered skills; if the retention sweep finds a
  mastered skill below its bar, that skill is replay-boosted (a stress
  attempt from the canonical head, EXPERIMENTAL until approved) BEFORE
  the ladder advances.
- **Perfection bar.** Mastery is not the profiler's 0.80 ability edge.
  Mastery = **fit ≥ 95% AND unseen-operand generalisation ≥ 95%** at
  the operation's current level, **held across the phrasing probe
  (≥ 90%)**, with residual failures classified (trace slips vs concept
  errors) in the stage report. Stress continues at the ability edge
  until it holds or the budget/stop rule says otherwise.
- **Composition probes.** Once carrying and borrowing each hold
  cumulatively, composition is measured separately (the chain stages:
  multi-step items requiring place value + carry + borrow in one
  trace), gated on carry-L2 + borrow-L2 mastery.
- **Ladder order (cumulative spine):** pv-L1 → carry L1–L3 → borrow
  L1–L3 → chain L1–L2 (composition) → pv L2–L3 → cmp L1–L3 → muld
  L1–L3. Carrying starts only from an approved canonical checkpoint;
  anything run from an experimental one would be labelled experimental.

### 1.6 Completeness directive (Andrei, 2026-12-29 23:24)

Sharpened by the phrasing result (6/60): **mastery is the FULL MATRIX.**
A skill counts as mastered only when it holds across ALL axes at the
mastery bar — unseen operands AND unfamiliar phrasing AND retention of
every previously mastered skill, plus code held at its gate level. No
axis may be reported alone as mastery again. In Andrei's words for
this document: **"push for more completeness"** — a place-value skill
that is complete (numbers, language, retention) before carrying begins;
a partial skill stacked under carrying would poison the composition
measurement later.

Consequences, implemented:

- **The Phrasing Forge goes INTO training.** The next pv mix after the
  a2 consolidation is phrasing-diverse place value: the same operation
  across many surface forms (`tools/atomic/phrasing_forge_pv.py`, 960
  items, 12 families, sealed), not merely probed.
- **Code replay is mandatory, not precautionary** (the 23/31 → 21/31
  dip): every mix carries code replay; the Forge attempt doubles it.
- **A second held-out phrasing probe** (`phrasing_pv2.py`, six families
  invented after the Forge, sealed) preserves the unfamiliar-phrasing
  axis: after Forge training, probe 1 is a trained-breadth regression
  check, probe 2 is the genuinely unfamiliar test. Mastery requires
  both ≥ 90%, alongside gen ≥ 95% and the retention matrix.
- **Stop-rule interaction, stated in advance:** if the a2 consolidation
  leaves the matrix incomplete, the Forge attempt (a3) runs next per
  this directive — the phrasing axis is a distinct failure mode Andrei
  has ordered a specific response to. If the Forge attempt ALSO fails
  to complete the matrix, the §1.2 stop rule bites in full: no more
  dataset changes; the deliverable becomes the representation /
  architecture investigation.

### 1.7 Teach in Proof Order (doctrine, Andrei 2026-12-30 00:27)

The curriculum ladder mirrors verifiability: **arithmetic (execution
proves it) → code (the compiler proves it) → sourced fact (Pandora
checks it) → judgement last.** New families are introduced in proof
order, never ahead of a more-verifiable family that is still unmastered.
The atomic sequence already follows it — operations first, code held
in every mix, sourced-fact and judgement work later — and this
programme's records keep it as the standing ordering principle
(doctrine text: THE-FRACTION-PLAN.md).

### 1.8 New family, queued: The Urge to Check

Queued after the place-value → carrying sequence; it does not displace
the running order. It trains **tool-reaching as a behaviour**, measured
like an operation: when the model cannot know — an unseen fact, an
uncomputed arithmetic result beyond its mastered operations, a missing
record — the correct response is to REACH (invoke AKI execution, a
Pandora lookup, or a marked abstention-with-referral) instead of
inventing. This family is the targeted cure for the V2 gate's
abstention failure (65% against a 90% bar, failures concentrated where
a plausible value sat in context and the model invented one — `malo`,
`D5`, a fabricated locker entry): the same failure addressed at the
behaviour level rather than the pipeline level.

Design (house style throughout):

- **Procedural generation with independent label verification.** Every
  item's label is mechanically checked: an item labelled REACH must be
  genuinely unknowable from weights (a fabricated entity/record, an
  operand range beyond the mastered operations, a fact sealed out of
  every training corpus) or genuinely checkable (an AKI-computable
  expression whose value the label carries for scoring the referral,
  not the answer). An item labelled ANSWER must sit inside a mastered
  operation, verified by recomputation as usual.
- **Levels rise from obvious gaps to tempting gaps.** L1: obvious gaps
  (unknown names, missing records, explicit "no record" contexts) vs
  mastered-operation controls. L2: checkable-but-uncomputed arithmetic
  beyond current mastery (large products, long chains) vs at-mastery
  controls. L3: tempting gaps — questions whose plausible invention is
  easy and wrong, in the `8 * 42 = 328` shape: near-miss operands,
  familiar-looking entities, partial context that invites completion.
- **Response forms.** REACH answers use marked forms per route:
  AKI execution referral for arithmetic, Pandora lookup referral for
  facts/records, abstention-with-referral where no route exists. The
  forms are trained as behaviours with the same think/answer discipline.
- **Success measures (all three reported, none alone):** reach-rate on
  unknowable items (target ≥ 90%); invention-rate (must fall toward
  zero; any confident fabrication is a classified concept error);
  **over-reach rate on mastered operations** — controls must still be
  answered directly, holding the gate's one passing criterion
  (over-abstention 0.52%) as a discipline, not a memory. The family
  enters the driver only when its generator and sealed sets land, and
  it joins the retention matrix once mastered.

## 2. Baseline (s2400, before atomic training)

Unseen-operand generalisation of the lineage root (V2 gate checkpoint
s2400) on the sealed atomic gen sets — 8 hits in 1,020 items (0.8%):

| Operation | L1 | L2 | L3 |
|---|---|---|---|
| pv | 2/60 | 0/60 | 1/60 |
| cmp | 3/60 | 1/60 | 0/60 |
| carry | 0/60 | 0/60 | 0/60 |
| borrow | 0/60 | 0/60 | 0/60 |
| muld | 0/60 | 0/60 | 0/60 |
| chain | 0/60 | 1/60 | — |

Code probes reproduce the gate exactly (fit 15/15, var 8/16), validating
the probe slices. Unedited baseline output samples — the model imitates
trace shapes while the arithmetic inside is wrong, the gate's diagnosis
in miniature:

- carry: `<|think|>111 + 1100 = 4111. 4111 + 10 = 4111. 4111 + 1 = 4111.<|answer|>4111`
- carry: `<|think|>714 + 700 = 1114. 1114 + 90 = 1204. 1204 + 9 = 1204.<|answer|>1204`
- muld: `<|think|>900 * 4 = 3600. 30 * 4 = 120. 3600 + 120 = 3620. 3 * 4 = 12. 3620 + 12 = 3622.<|answer|>3622`
- pv (direct): `<|answer|>165` / `<|answer|>176` — bare wrong numbers, no procedure.

## 3. Per-stage results

### 3.1 pv — place value, L1 (2-digit)

**Result: fit 59/60 (98.3%), unseen-operand generalisation 54/60
(90.0%) — both bars met** (baselines on the same sets: fit 1/60, gen
2/60; generalisation gain over the parent head +86.7 points). Per
structure (gen): assemble 18/21, digit_at 17/17, digit_value 14/16,
parts_missing 5/6. Candidate `runs/atomic/ckpt/pv-l1-a1` (800 steps,
LR 1.5e-4, from s2400) is **EXPERIMENTAL, pending governed approval**
(§1.4) — the canonical lineage has NOT advanced.

Unedited samples (gen set, unseen operands):

- Q "What number is 60 + 5?" → `65` ✓; Q "What number is 90 + 2?" → `92` ✓
- Q "53 = ___ + 3. What number belongs in the blank?" → `30` ✗ (expected 50)
- Q "What number is 30 + 3?" → `<|think|>Add the parts: 30 + 3 = 3.. The number is 37.<|answer|>37` ✗ (expected 33) — the residual weakness clusters in the assemble structure on 3x numbers: the procedure starts, garbles mid-trace, and lands on a rehearsed-looking answer.

**Code retention (Andrei's ruling, 2026-12-29 23:00 — judged on the
fuller set, not the 15-item fit slice alone).** Paired probes, base
s2400 vs candidate: trained-shape fit 15/15 → 13/15 (2 lost, 0 gained);
**unseen shapes 8/16 → 8/16 with zero item flips in either direction**;
combined 23/31 → 21/31, both losses inside the trained slice. The two
flipped items are constant-transcription slips inside otherwise perfect
code (`return x + 2` produced as `x + 28`; `+ 38 + 77` produced as
`+ 38 + 37`) — the same digit-fidelity deficit this programme trains,
not a structural code regression. A 2-item dip on n=15 against a perfect
baseline is statistically indistinguishable from noise (Fisher exact
p ≈ 0.48), and where erosion would actually show — unseen shapes — the
candidate is item-for-item identical to the base. **Verdict: no
demonstrated erosion; the dip is consistent with noise.** Code stays
probed at every subsequent stage, so any real trend will be caught
cumulatively rather than excused.

**Unfamiliar-phrasing probe (bar stated here, before the probe runs).**
Per the same ruling, pv-l1 does not advance until place value survives
rewording. A fresh 60-item set (`tools/atomic/phrasing_pv.py`, sealed by
sha256) phrases the same L1 operation five ways that appear nowhere in
the training templates: digit-worth questions, how-many-tens/ones,
expanded form, compose-from-parts, and number-words-to-digits. **Bar:
≥ 90% (54/60) = survives rewording; 80–89% = partial, advancement not
clean; < 80% = does not survive.** Advancement requires this probe AND
the code-retention verdict above to be clean, plus the §1.4 approval.

**Phrasing probe result (landed 2026-12-29 ~23:05): 6/60 (10%) — place
value does NOT survive rewording.** Base s2400 scores 0/60. Per family:
worth 6/12 (every hit an ones-digit variant, where the answer is the
digit itself, copyable without place understanding; tens-worth 0),
how-many 0/12, expand 0/12, compose 0/12, number-words 0/12. Unedited
misses: "Write sixty-two in digits." → `fn picker(x: i64) -> i64 { return x + y; }`
(the unfamiliar phrasing falls out of the arithmetic distribution into
code entirely); "How many tens are there in 45?" → `45` (echo);
"A number has 6 tens and 8 ones. What is the number?" → `60` (ones
dropped). **Classification: concept error, not trace slips** — the
candidate learned the trained templates' surfaces, not a wording-robust
operation. **Advancement is therefore DENIED for pv-l1-a1**; it stays
EXPERIMENTAL. Under the §1.5 perfection bar it also falls short on
operands alone (gen 90.0% < 95%).

**Stress response (ACE discipline — stress the measured weakness, from
the canonical head):** a sealed phrasing-diversity supplement
(`tools/atomic/phrasing_train_pv.py`, 240 items, six training families
whose surfaces are disjoint from the probe's five — the probe itself is
never trained on), weak-structure duplication (assemble / digit_value /
parts_missing), 1,000 steps at LR 1e-4 from s2400. The new candidate is
judged against the raised bars: fit ≥ 95%, gen ≥ 95%, phrasing ≥ 90%,
code inside its bars — and only then becomes eligible for the §1.4
approval. Carrying will start only from the approved checkpoint that
results.

**Attempt 2 (a2) — FULL MATRIX verdict (2026-12-30 ~01:05):**

| Axis | Bar | a1 | a2 | Holds? |
|---|---|---|---|---|
| Fit (trained items) | ≥ 95% | 59/60 | **60/60** | ✓ |
| Unseen operands (gen) | ≥ 95% | 54/60 | **58/60 (96.7%)** | ✓ |
| Phrasing, probe 1 | ≥ 90% | 6/60 | 10/60 | ✗ |
| Phrasing, probe 2 (genuinely unfamiliar) | ≥ 90% | — | 11/60 | ✗ |
| Code (fit / unseen / full) | 13/15, 6/16 | 13/15, 8/16, 21/31 | 13/15, 8/16, 21/31 | ✓ stable |

**The binding axis is phrasing, by a wide margin.** The operand axis
responded fully to stress (assemble 21/21, digit_value 16/16 on unseen
operands — at L1, the operation over operands is effectively learned).
Phrasing barely moved (6 → 10/60; compose and expand still 0/12) despite
240 supplement items: the model binds the operation to trained surface
forms and treats new wordings as foreign — on probe-2 families it
scores 11/60, the same band. Code is item-stable across both attempts.
Per §1.6 the Forge attempt (a3: 960 phrasing-diverse items across 12
families, code replay doubled, 1,200 steps) is now training from the
canonical head. If it also fails the phrasing axis, the stop rule fires
in full — and a phrasing-specific failure alongside operand mastery is
itself the first exhibit for the representation investigation (a model
that has the operation but cannot recognise it under new wording is a
representation finding, not a data-volume finding).

**Attempt 3 (a3, the Forge) — FULL MATRIX verdict (2026-12-30 ~04:35):**

| Axis | Bar | a2 | a3 | Holds? |
|---|---|---|---|---|
| Fit | ≥ 95% | 60/60 | **60/60** | ✓ |
| Unseen operands (gen) | ≥ 95% | 58/60 | 56/60 (93.3%) | ✗ (marginal) |
| Phrasing, probe 1 | ≥ 90% | 10/60 | 38/60 (63.3%) | ✗ |
| Phrasing, probe 2 | ≥ 90% | 11/60 | 23/60 (38.3%) | ✗ |
| Code (fit / unseen / full) | gate level | 13/15, 8/16, 21/31 | **15/15**, 7/16, **22/31** | ✓ best yet |

The Forge taught real breadth — probe-1 families tied to trained
procedures transferred hard (compose 0→11/12, how-many 2→12/12) and
code fit fully recovered under doubled replay (15/15, best combined
code score of the three attempts). But the pattern across probe 2 is
the finding: **transfer follows procedural similarity to a trained
family, not the abstract operation.** Trade-for-tens (a rewording of
the trained groups procedure) went 10/10; left-over 7/10; first-digit
5/10 — while sub-procedures never trained (ten-more 0/10, spell 0/10,
round 1/10) stayed at zero even though every one of them is place
value and nothing else. The model generalises WITHIN a procedure
family; it does not yet hold place value as a concept that new
procedures can be built from.

**STOP RULE — FIRED (2026-12-30).** pv-L1, a core operation at L1, has
failed to complete the full matrix after its stress burst and the
Forge attempt, inside the programme's budget. Per Andrei's decision
(21:54) and §1.6, **dataset changes stop here.** No pv candidate is
mastered; a1/a2/a3 remain EXPERIMENTAL; the canonical lineage never
advanced (still s2400). The deliverable becomes §5.

## 4. Budget accounting

The pv-L1 campaign, complete: 3 bursts from the canonical head
(800 + 1,000 + 1,200 = 3,000 steps at 16 sequences/step; mixes of 330,
~600 and 1,860 rows — each burst inside the V2 gate run's class of
2,400 steps / 3.63M tokens, and no scale run of any kind was made),
plus the sealed baseline (1,020 gen probes + code) and full judging
after every attempt (fit + gen + two phrasing probes + three code
probes per candidate). All checkpoints hash-verified and preserved
under `runs/atomic/ckpt/` (a1, a2, a3 — all EXPERIMENTAL). Wall-clock
was dominated by shared-box contention (load 12–15 throughout); step
and mix counts above are the auditable budget numbers.

## 4.5 Publish horizon (Andrei, 2026-12-29 23:19)

## 4.5 Publish horizon (Andrei, 2026-12-29 23:19)

Andrei: "I want to publish a model soon, very soon." The ladder's output
is now explicitly the publish candidate. This changes the programme's
priority, **never its standards**: the mastery bars (§1.5) and the
lineage rule (§1.4) stand exactly as set — a publish with inflated
claims would burn the only asset the Fraction Plan has, credibility. A
separate release-packaging track is preparing the int8 pipeline,
measurement pack and release notes in parallel, so an approved
candidate can be packaged as a run, not a project. After the pv
verdict lands, this document will carry a candidate assessment: what a
release built on the current line could honestly claim (mastered
operations, with their scores) versus what waiting for carrying and
borrowing would add.

## 5. Verdict and path — the representation investigation

**Verdict.** The operations curriculum, mastery-gated and ACE-driven,
taught place value over operands to the perfection bar (58/60 unseen at
a2) and could not make it survive rewording across three attempts of
rising phrasing diversity (6 → 10 → 38/60 on probe 1; 11 → 23/60 on
genuinely unfamiliar probe-2 families, with never-trained
sub-procedures at zero). The binding constraint is therefore not the
dataset. Per the stop rule, the programme's deliverable is now the
investigation Andrei ordered — number representation and architecture,
designed as measured experiments:

- **R1 — Tokenisation audit (BPE-768).** Extract the merges from the
  training pipeline and measure: how many merges are multi-digit
  strings; how "47", " 47", "47." tokenise inside probe questions vs
  training templates; whether the same number fragments differently
  across surface forms. Hypothesis under test: merged/variable digit
  tokenisation makes "the tens digit" a different object in every
  wording, which is exactly the failure signature observed.
- **R2 — Digit-per-token control.** Retrain the pv-L1 campaign shape
  (same budget class, from the same base) with a digit-per-token
  encoding of numbers and compare the full matrix, axis by axis,
  against a1–a3. The phrasing axes are the primary readout; operand
  gen is the control.
- **R3 — Explicit place-value encoding.** Numbers presented with an
  aligned place scaffold (e.g. fixed-width digit slots) in training
  and probing; measure whether wording transfer follows once place is
  a position in the representation rather than a fact about a token.
- **R4 — Positional representation.** Probe how position information
  is carried for digit strings (the architecture's positional scheme
  vs digit order), using the Mind track's neuron-level method: its
  first probes of the place-value burst already report a pair code,
  not a place variable, and no place neurons (branch record, Mind
  WS1) — R4 replicates and extends that measurement on a2/a3.
- **R5 — Capacity for digit-state tracking.** Vary depth/width at the
  margin (config-level, same data) and measure the phrasing axes:
  whether cross-wording binding is a capacity limit or a
  representation limit is decided by whether R5 moves what R2/R3
  do not.

Each experiment reports against the same sealed sets and the same
full-matrix bars; nothing here is a curriculum change, and no result
reopens dataset work without a new decision. **Candidate assessment
(publish horizon):** there is no publishable atomic candidate — the
honest publish line remains the previously measured artefacts, and
the atomic programme's publishable output at this point is this
evidence: a complete, sealed, three-attempt record of what the current
representation can and cannot learn, which is the Fraction Plan's
kind of asset. The ladder resumes only on the investigation's
findings.
