# Symbolic Controller — Stage 1 Results

Status: **COMPLETE. Stage 1 FAILS its headline bars.** The hybrid
machinery is proven sound; the learned selector — the component
that had to be intelligent — does not transfer to unfamiliar
phrasing, and the complete hybrid does not beat the neural-only
baseline overall. Per the governing mission's failure rule, the
failure is diagnosed below, the checkpoint is preserved, and no
successor training programme is launched. Nothing is promoted,
deployed, or released; the release hold is intact; the served
model remains s90163.

Design: `docs/v1/SYMBOLIC-CONTROLLER.md` (incl. §13 mission
addendum). Tools: `tools/controller/`. Run artefacts:
`/root/cordon-diagnosis/runs/ctrl/` (dumps, labels, heads, results,
logs, transcript). Recovery record:
`/root/cordon-diagnosis/runs/archphase/RECOVERY-CONTROLLER-S1.md`.
All checkpoints EXPERIMENTAL; lineage stays s2400; main untouched.

## 1. The working demonstration (raw answers, unedited)

The isolated interactive hybrid checkpoint is the `controller`
binary's `ask` subcommand plus the run-directory driver
`ask-driver.sh` — standalone, not wired into the live preview.
Access route: on the VPS,
`/root/cordon-diagnosis/runs/ctrl/build/controller ask
<model.cinf> <heads> <question-file>` from the clone root
`/root/cordon-archphase`. It prints the selected operation, the
bound arguments, the execution, the answer, and the Bleed mark.

24 questions were fixed in advance (`questions.txt`) and driven
through it; the full unedited transcript is preserved at
`/root/cordon-diagnosis/runs/ctrl/transcript.txt`. Outcome: **8
correct, 3 wrong, 13 no-answer** (12 abstentions, 1 binding
failure). Verbatim excerpts:

- "In the number 47, which digit is in the tens place?" →
  `SELECTED: DIGIT_AT (probability 0.879…)` · `DIGIT_AT(47, 1) = 4`
  · `ANSWER: 4` · `BLEED: PROVEN` ✓
- "What number is 25 + 31?" → `ASSEMBLE(25, 21) = 46` ·
  `ANSWER: 46` ✗ (expected 56 — the NUM head misread the second
  span, 31 → 21)
- "How many tens are there in 92?" → `ASSEMBLE(92, 0) = 92` ·
  `ANSWER: 92` ✗ (expected 9 — wrong operation selected)
- "Compute 46 + 37." → `ASSEMBLE(46, 67) = 113` ✗ (expected 83 —
  span misread 37 → 67)
- "What is 7 times 8?" → abstains (top probability 0.495 < τ 0.7) —
  correct abstention on an out-of-vocabulary operation.
- "What is the capital of France?" → abstains — correct.
- "Tell me a joke." → `SELECTED: ASSEMBLE (probability 0.828…)`
  then `binding failed` → no answer (NO-CLAIM). The binder caught
  what the selector got wrong.
- "What is the value of the ones digit of 83?" → abstains
  (0.406 < 0.7) — an over-abstention: a pool operation in a
  reworded surface form.

## 2. Execution accuracy (independent of selection)

Every operation was measured against an independently written
native-i64 reference on generated cases (BAR-EXEC: 100% required):

| operation | cases | accuracy |
|---|---|---|
| DIGIT_AT | 10,000 | 100.0% |
| PLACE_VALUE | 10,000 | 100.0% |
| WORTH | 10,000 | 100.0% |
| ASSEMBLE | 10,000 | 100.0% |
| COMPOSE | 10,000 | 100.0% |
| MISSING_PART | 10,000 | 100.0% |
| EXPAND | 10,000 | 100.0% |
| ADD_TEN | 10,000 | 100.0% |
| ROUND_TEN | 10,000 | 100.0% |
| ADD | 20,000 | 100.0% |
| WORDS_TO_NUMBER | 100 (whole domain) | 100.0% |
| NUMBER_TO_WORDS | 100 (whole domain) | 100.0% |

**BAR-EXEC: PASS.** The label derivation was verified the same
way: executing every mechanically derived (operation, arguments)
pair reproduces the item's sealed expected answer — pool 180/180,
fit/gen/phr1/phr2/carry 60/60 each, zero mismatches; the code sets
are declared out-of-vocabulary on all 31 items.

## 3. Selection, binding, final correctness (sealed sets)

OPERATION SELECTION and ARGUMENT BINDING (joint, over all items)
and FINAL CORRECTNESS, per set. Neural-only and hybrid scores are
in separate, labelled columns and are never mixed.

| set | ORACLE sel/bind/final | ROUTER sel/bind/final | HYBRID (learned, A2a) sel/bind/final | NEURAL-ONLY (A2a) final |
|---|---|---|---|---|
| fit (60) | 1.00 / 1.00 / 60 | 1.00 / 1.00 / 60 | 0.983 / 0.983 / **59** | 60 |
| gen (60) | 1.00 / 1.00 / 60 | 1.00 / 1.00 / 60 | 0.850 / 0.833 / **50** | 56 |
| phr1 (60) | 1.00 / 1.00 / 60 | 1.00 / 1.00 / 60 | 0.000 / 0.000 / **0** | 10 |
| phr2 (60) | 1.00 / 1.00 / 60 | 1.00 / 1.00 / 60 | 0.167 / 0.050 / **3** | 8 |
| carry (60) | 1.00 / 1.00 / 60 | 1.00 / 1.00 / 60 | 0.000 / 0.000 / **32** | 0 |
| code-fit (15) | OOV-declared | abstains 15/15 | — / — / **0** | 0 |
| code-var (16) | OOV-declared | abstains 16/16 | — / — / **0** | 0 |

Notes that matter:

- **BAR-ORACLE: PASS** (100% final on all five sets) — execution
  and rendering are not the bottleneck; selection is.
- The **router is perfect on this material**, as the design's
  registered caveat predicted: the sealed sets are
  template-generated, so its score measures template regularity as
  much as task difficulty.
- **Carry is a taxonomy artefact, reported both ways.** Against
  the ADD label, learned selection is 0/60; but the selector fires
  ASSEMBLE on "Compute A + B." and ASSEMBLE *is* column addition,
  so 32/60 final answers are correct. Selection accuracy and final
  correctness genuinely come apart here, in the hybrid's favour —
  and the 32 must not be read as selection success.
- Binding is not the in-distribution bottleneck: conditional on a
  correct operation, joint binding is 1.00 (fit) and 0.98 (gen)
  for the A2a selector. When the form is known and the operation
  is right, the arguments bind.
- Covered-family detail (pool-trainable operations only): phr1
  howmany — neural 4/12, hybrid **0/12**. phr2 covered families —
  neural 7/30 (first_digit 2, left_over 3, trade 2), hybrid
  **3/30** (trade 3, first_digit 0, left_over 0).
- The s2400 comparison selector (identical protocol) shows the
  same verdict with a different failure flavour: fit 59 (selection
  1.00, binding 0.95), gen 52 (selection 1.00, binding 0.82), phr1
  8 (covered 0/12), phr2 1, carry 0 (it abstains on 59/60 "Compute"
  items where A2a fires ASSEMBLE). Checkpoint choice changes the
  flavour, not the outcome.

Abstention accounting (learned, A2a): fit — 1 abstention, all
over-abstention; gen — 9, all over-abstention (τ = 0.7, chosen by
the registered pool-OOF rule, costs 15% of the in-distribution
generalisation set); phr1 — 42 abstentions (31 correct on
out-of-vocabulary operations, 11 over on the covered family),
18 wrong-operation executions; phr2 — 37 (20 correct, 17 over),
16 wrong-operation executions; code — 23/31 correct abstentions,
**8 code prompts answered confidently with place-value
operations** (wrong answers carrying PROVEN marks for the wrong
claim).

Bleed marks (learned hybrid): **CONTRADICTED = 0 in every set**
(BAR-BLEED: PASS — every claim the system made reproduced from
its bundle alone). PROVEN counts equal executed counts (fit 59,
gen 50, phr1 18, phr2 16, carry 60, code 8); the remainder are
NO-CLAIM (abstentions and binding failures). A PROVEN mark here
certifies that the *executed operation's* answer reproduces — it
says nothing about whether the right operation was chosen, and
the 8 code-set PROVENs are the standing example.

## 4. Composition (sealed set, sha256 c9bc30a3…c307f57)

60 procedurally generated two-operation items (templates G1–G10),
sealed before use, evaluation-only; the second operation consumes
the first's result through symbolic state's R register.

| system | cycle-1 sel/bind | cycle-2 sel/bind | final |
|---|---|---|---|
| oracle | 60/60 · 60/60 | 60/60 · 60/60 | **60/60** |
| router | 24/60 · 24/60 | 60/60 · 60/60 | **30/60** (covered 24/36) |
| learned | 4/60 · 2/60 | 5/60 · 0/60 | **0/60** |

The composition *mechanism* is proven (oracle chains execute
perfectly through R). The learned selector cannot drive it:
two-clause prompts sit far outside the pool's surface forms, and
cycle-1 selection is already wrong 56/60 times.

## 5. Verdict against the pre-registered bars

- BAR-EXEC — **PASS** (100.0% every operation).
- BAR-ORACLE — **PASS** (100% final on all five sets).
- BAR-COVERED — **FAIL.** Joint selection on covered subsets:
  fit 98% ✓, gen 83% ✓, phr1 0% ✗, phr2 ~10% ✗ (bar 70%). Final
  correctness vs 3× neural on the same items: fit 59 vs 60 ✗,
  gen 50 vs 56 ✗, phr1-covered 0 vs 4 ✗, phr2-covered 3 vs 7 ✗.
  (The 3× clause was miscalibrated for fit/gen, where the neural
  model is already at ceiling — recorded as a bar-design error.
  The bar fails on phrasing on the merits regardless.)
- BAR-HYBRID — **FAIL.** phr1 0/60 (bar >10), phr2 3/60 (bar >8),
  gen 50/60 (bar ≥55); fit 59/60 ✓ only.
- BAR-ROUTER — **FAIL.** The learned selector does not exceed the
  deterministic router's joint selection on covered families
  anywhere; on this material **the learned selector is not yet
  justified over rules**.
- BAR-BLEED — **PASS** (0 contradicted; 100% of claims reproduce).

## 6. Diagnosis — the specific failure

1. **Selection keys on surface form, not on the operation.** The
   operation head's pool cross-validation was 0.978 — the
   promptlast state separates the four pool *forms* cleanly. Under
   unfamiliar phrasing of the *same* operations, selection falls
   to 0.0–0.17. The selector learned "what this kind of sentence
   usually asks" in exactly the way the neural model did; moving
   the decision into a head did not move it off the surface.
2. **Softmax confidence is not a calibrated abstention signal
   under shift.** τ = 0.7 (the registered rule, from pool
   out-of-fold coverage) simultaneously over-abstains on covered
   material (9/60 gen, 11/12 howmany) and passes confident errors
   elsewhere (17 wrong executions on phr1, 8 on code prompts).
3. **Binding and execution are sound; operand reading is not
   perfect.** Conditional binding ≈ 1.0 in-distribution, but the
   NUM heads still misread unseen spans (31 → 21, 37 → 67 in the
   transcript) — the same operand fragility the architecture
   phase measured, smaller in degree.
4. **One genuine positive signal:** A2a's selector transfers
   "add the two numbers" across the ASSEMBLE→"Compute" surface
   change (32/60) — operation-level, not purely lexical, in that
   one case; s2400's does not (abstains). It is checkpoint luck,
   not a mechanism, until it can be produced on purpose.

## 7. Size, memory, latency (measured, research harness)

| | hybrid candidate (A2a + heads) | served s90163 |
|---|---|---|
| base weights | 78,723,220 B (FP32 .cinf) | 78,772,468 B (FP32) |
| selector heads | 4,446,975 B (f64 text) | — |
| verified INT8 model | not built for the hybrid (estate rehearsal for this config: 20,616,001 B) | 20,616,001 B |
| process peak RSS | 622,780 KB ≈ 608 MiB (ask process, research binary) | 175.2 MiB (estate release harness) |
| per-question latency | forward 289–1,203 ms in-process; select+execute < 2 ms; ≈1.5 s end-to-end per invocation incl. load | — (serving path not measured here) |

The RSS figures are not like-for-like (research binary with the
full training bundle linked vs the estate's serving harness) and
are reported as measured, not as a serving claim. No throughput
claim is made: the harness answers one question per process.

**Exact candidate hash:** base checkpoint A2a — manifest
`d2b3b1a9…`, file sha256
`4b5b9bdb4c1a7e5152ee5aec15aec656da82e057734ec239d595f267137fb7f3`;
selector heads sha256
`d66a495cfb0ed89df040ff57001e78001c73d205a9be34274d7eab3130b2ddba`.
Comparison on these sets: s90163 probed neural-only scores
fit 0/60, gen 0/60, phr1 1/60, phr2 0/60, carry 0/60, code 0/15 +
0/16 — it predates the place-value curriculum entirely; the
comparison shows the estate's served model cannot do this task
family at all, which is context for the programme, not a claim
about the hybrid (the hybrid's own baseline for judgement is the
burst lineage's neural scores in §3).

## 8. Every remaining limitation

1. The learned selector covers 4 of 12 operations; the other 8
   are unreachable by learning (registered coverage limit of the
   pool), so most phrasing families can only ever be abstained on
   or misrouted.
2. Selection does not transfer across phrasing — the central
   negative result.
3. Abstention is uncalibrated off-distribution (see §6.2).
4. Composition works mechanically but the learned system scores
   0/60 driving it.
5. The router dominates the learned selector on this material.
6. The hybrid artefact is single-cycle, place-value-domain only,
   one question per process; its size/RAM/latency are
   research-harness figures, and no INT8 serving artefact was
   built for it.
7. Covered subsets of the phrasing sets are small (12 and 30
   items); the phrasing estimates are coarse.
8. The heads are f64 text (4.4 MB) — a research serialisation,
   not a serving format.

## 9. Release recommendation

**Do not promote, deploy, or release anything from Stage 1.**
The hybrid checkpoint stays an isolated research artefact in
`/root/cordon-diagnosis/runs/ctrl/`; the served model remains
s90163 under Seal; the release hold stands. What Stage 1 earned
is machinery and knowledge, not a model: an exactly-verified
executor, a proven composition mechanism, a working Bleed
claim-check loop with zero contradicted claims, and a precise
negative result — *a selection head trained on canonical forms
inherits the forms, not the operations*.

## 10. What Stage 2 should be (for Andrei's decision; not launched)

The bottleneck is the selector's training distribution, not the
architecture around it. In order:

1. **Widen the selector's training material beyond the four
   canonical forms** — phrasing-variant *training* items for the
   same operations (from the pool's generator family or newly
   generated training-side material; the sealed phr1/phr2 sets
   remain evaluation-only forever). This needs Andrei's ruling:
   it is a training-data decision, adjacent to the dataset stop
   order, and Stage 1 does not take it unilaterally.
2. **A calibrated abstention mechanism** (an explicit
   out-of-distribution signal, not a softmax threshold) before
   any wider exposure — the current head answers code prompts
   confidently, which no deployment should inherit.
3. Only after (1) shows phrasing transfer on the sealed sets:
   revisit composition driving and the wider operation coverage.

Per the failure rule, Stage 1 stops here: checkpoint preserved
(heads + base, hashes in §7), evidence in-tree and in the run
directory, no speculative successor launched.

## 11. Provenance addendum (added before final landing)

An integrity review (Abstention Calibration engine, design §8)
found that the tools as first committed (`55285ea`) carried
gradient settings (lr 0.5, 150 epochs) under which the weights
verifiably explode, while the artefacts had been produced with
the corrected settings (lr 0.02; CV 400, final 1000, NUM 500
epochs). The divergence was real at that commit. It was closed by
commit `5c8ac39` — which carries the as-built settings at every
training call site and documents the diagnosis in the tool header
— before the results above were written. To land it clean, the
agreement is now demonstrated, not asserted: the controller was
rebuilt from the committed tree at `450be51` and the A2a selector
retrained from the same pool dumps and labels; the resulting
heads file is **byte-identical** to the artefact heads every
number in this report rests on (sha256 `d66a495c…`, both copies).
Committed code reproduces the artefacts exactly.

Full suite on the final tree: **ALL 130 TESTS PASSED**, including
ok 76 (compliance gate, ADR-004) — log
`/root/cordon-diagnosis/runs/ctrl/logs/suite-final2.log`. (The
first suite attempt stopped at test ~97 on the known
`/tmp/cordon-*` stale-directory collision — `ld: cannot open
output file /tmp/cordon-ckptguard: Is a directory` — an
environmental defect of the suite, recorded at the 2026-12-30
main integration; after clearing nine stale directories the
re-run passed end-to-end.)
