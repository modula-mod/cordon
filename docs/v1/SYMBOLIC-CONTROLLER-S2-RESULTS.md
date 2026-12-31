# Symbolic Controller — Stage 2 Results

Status: EXPERIMENTAL. Branch `controller/stage2` from
`4537deb`. Design and pre-registered bars:
`docs/v1/SYMBOLIC-CONTROLLER-S2.md` (commit `0ca6f55`, written
before any Stage 2 training). Corpus seal: commit `2eaf9d9`
(generator + manifest) before any training on the widened
material. Artefacts: `/root/cordon-diagnosis/runs/ctrl2/`.
Recovery: `/root/cordon-diagnosis/runs/RECOVERY-CONTROLLER-S2.md`.

One variable changed against Stage 1: the selector's training
material. Architecture, trainer settings, τ rule, checkpoints
(A2a primary, s2400 comparison), sealed evaluation sets — all
unchanged.

## 1. The widened corpus

Generator `tools/controller/stage2_gen.cor` (Cordon): per
operation, 4 training templates (bank A) and 3 held-out
templates (bank B) over the frozen pool's own structures;
operands from disjoint LCG streams (train seed 602311,
held-out seed 917431). Every expected answer computed by the
Stage 1 executor at generation time; no hand-written answers.

| corpus | items | sha256 |
|---|---|---|
| widened training (bank A) | 576 (48/op × 12) | `29206948e8ccd78e72b0863f2f5941643dc6f15f44c3643128531e654e46d2d5` |
| combined training (pool 180 + widened 576) | 756 | concatenation, pool first |
| held-out variants (bank B) | 240 (20/op × 12) | `7c8d93635896b965c05b7bfb30f6d34ac7e183f6aacd4a130536b37c494fbadf` |

Exact-prompt overlaps: widened∩held-out 0; widened∩sealed
phr1/phr2 0; held-out∩sealed phr1/phr2 0.

**Coverage: 4 of 12 operations (Stage 1) → 12 of 12.** The
Stage 1 label derivation was extended mechanically (quoted
number-words phrase; ±10 shift from metadata) — no labels by
hand. Label verification by execution: combined training
756/756 reproduced, held-out 240/240 reproduced, 0 mismatches
(BAR-S2-LABELS PASS). One pre-seal correction is recorded in
the manifest: a bank-B WORTH template named the digit before
the number and failed the derivation's span order; it was
reworded and the set regenerated before sealing — the label
gate caught it, which is what the gate is for.

## 2. Training (settings identical to Stage 1)

CV chose λ=1.0 for both heads on A2a (OP CV acc 0.729 — the
12-class problem is honestly harder than Stage 1's 4-class
0.978) and the τ rule found **no candidate with OOF coverage
≥ 0.90** (best 0.583 at τ=0.30); τ fell back to 0.30. On
s2400 the rule was satisfiable: τ=0.40 (OOF coverage 0.938).
Train accuracy (A2a): OP 0.868, PLACE 0.982, NUM ≈0.99–1.0.
(s2400: OP 1.0, PLACE 0.938.)

## 3. Four systems, final correctness

Neural-only and hybrid scores are reported separately
throughout (Andrei's standing rule). Stage 1 learned numbers
are the same protocol on the same sealed sets.

| set | n | oracle | router | learned S2 (A2a) | learned S1 (A2a) | neural-only (A2a) |
|---|---|---|---|---|---|---|
| fit | 60 | 60 | 60 | **59** | 59 | 60 |
| gen | 60 | 60 | 60 | **53** | 50 | 56 |
| phr1 | 60 | 60 | 60 | **15** | 0 | 10 |
| phr2 | 60 | 60 | 60 | **16** | 3 | 8 |
| carry | 60 | 60 | 60 | **18** | 32* | 0 |
| code-fit | 15 | 0 (abstains) | 0 (abstains) | 0 | 0 | — |
| code-var | 16 | 0 (abstains) | 0 (abstains) | 0 | 0 | — |
| composition | 60 | 60 | 30 | **3** | 0 | — |
| held-out variants | 240 | 240 | 7 | **42** | — | 37 |

*Stage 1's carry 32 and Stage 2's 18 are the same
rendering-based final count; the op-label story differs (see
§6). s2400 learned S2, for comparison: fit 58, gen 56,
phr1 11, phr2 24, carry 3, held-out 18, composition 0.
Neural-only on the held-out set was measured fresh with the
archphase probe (its own field-3 scoring, validated against
the Stage 1 phr1/phr2 numbers): 37/240.

## 4. Selection and binding, separately (learned S2, A2a)

| set | selection acc | binding joint (all) | binding given selection |
|---|---|---|---|
| fit | 0.983 | 0.983 | 1.000 |
| gen | 0.883 | 0.883 | 1.000 |
| phr1 | 0.233 | 0.233 | 1.000 |
| phr2 | 0.267 | 0.267 | 1.000 |
| carry | 0.217 | 0.083 | 0.385 |
| held-out | 0.183 | 0.171 | 0.932 |

Binding remains strong where selection fires (held-out
conditional 0.93); carry is the exception (NUM span misreads
on addition prompts persist).

## 5. Abstention pairs (correct-abstention / over-abstention)

Learned S2 (A2a): fit (0/1), gen (0/6), phr1 (0/42),
phr2 (0/37), carry (0/21), held-out (0/186), code-fit (13/0),
code-var (14/0). The head abstains on 77.5% of held-out
items. Conditional on answering, held-out final accuracy is
42/54 = 78% and selection accuracy 44/54 = 81% (post-hoc
decomposition, not a bar): **the failure is coverage, not
choice quality.** This is the Calibration engine's finding
recurring at the selector level — fitted confidence does not
manufacture a coveredness signal, and Stage 2 does not claim
otherwise.

Per-operation held-out (A2a learned, n=20 each): DIGIT_AT
answered 16, correct 16; WORDS_TO_NUMBER answered 14,
correct 14; ASSEMBLE 4/4; COMPOSE answered 5, correct 4;
NUMBER_TO_WORDS 1/1; ADD answered 6, correct 3; WORTH
answered 4, correct 0; MISSING_PART answered 3, correct 0;
ROUND_TEN answered 1, correct 0; PLACE_VALUE, EXPAND,
ADD_TEN answered 0. Two operations genuinely generalised to
unseen templates; the value/expansion family
(PLACE_VALUE, WORTH, EXPAND, ADD_TEN, ROUND_TEN) is a
coverage desert.

## 6. Bleed: execution vs choice

CONTRADICTED = 0 for every system on every set
(BAR-S2-BLEED PASS). Wrong-but-PROVEN items (PROVEN mark,
wrong final answer — the execution was certified, the choice
was wrong), learned S2 (A2a): fit 0, gen 0, phr1 3, phr2 7,
carry 21, held-out 12, code-fit 2, code-var 2 — 47 total.
The carry mass is the Stage 1 taxonomy story in a new shape:
on addition prompts the head answered ASSEMBLE 26 times
(executes as addition; 18 of the set's finals came from such
answers), ADD 13 times, abstained 21 — the op label and the
executed arithmetic disagree, and both counts are reported.

## 7. Bars vs results

| bar | result | verdict |
|---|---|---|
| BAR-S2-LABELS (100% execution-verified) | 756/756 train, 240/240 held-out | **PASS** |
| BAR-S2-PHR (phr1 >10, phr2 >8; beat S1 and neural) | 15, 16 | **PASS** |
| BAR-S2-CANARY (fit ≥58, gen ≥55) | fit 59, gen 53 | **FAIL** (gen by 2) |
| BAR-S2-HELDOUT (≥120/240, selection ≥0.55, ≥3× neural) | 42, 0.183, 42 vs 111 | **FAIL** (all three clauses) |
| BAR-S2-COMP (composition ≥6/60) | 3 (A2a), 0 (s2400) | **FAIL** |
| BAR-S2-BLEED (CONTRADICTED = 0) | 0 everywhere | **PASS** |
| BAR-S2-REPRO (byte-identical heads on rebuild) | sha256 `8aa9b037…` both copies | **PASS** |

Full suite on the final tree: **ALL 130 TESTS PASSED**,
including the compliance gate — log
`/root/cordon-diagnosis/runs/ctrl2/logs/suite-final.log`.

## 8. Predictions, graded (registered in the design doc)

| prediction | actual | grade |
|---|---|---|
| fit 59–60 | 59 | hit |
| gen 54–58 | 53 | miss by 1 |
| phr1 25–40 | 15 | miss (below) |
| phr2 20–35 | 16 | miss (below) |
| held-out final 132–168 | 42 | miss, badly |
| held-out selection 0.65–0.80 | 0.183 | miss, badly |
| composition 5–15 | 3 | miss (below) |
| code wrong-but-PROVEN 4–10 total | 4 | hit |

The systematic error in the predictions: they priced in the
conditional quality of the head's answers and did not price
the τ coverage collapse on unseen templates. The head learned
more than Stage 1's — and trusts itself less, on exactly the
inputs where trust was the claim.

## 9. Diagnosis (specific, per the failure rule)

1. Widening worked where it could be seen: phrasing sets
   0→15 and 3→16, both clear of neural-only; fit held at 59;
   DIGIT_AT and WORDS_TO_NUMBER generalise to unseen
   templates with perfect answered precision.
2. The binding constraint moved from *which operation* to
   *whether the head will answer at all*: no τ satisfied the
   Stage 1 coverage rule on A2a, and at the fallback τ the
   head abstains on 77.5% of unseen-template items while
   being right 78% of the times it does answer.
3. The value/expansion family did not generalise (near-total
   abstention on bank-B forms) — its bank-A forms were
   learned as surfaces, the same Stage 1 disease, one level
   up: four templates per operation is still a surface, not
   the operation.
4. Carry split three ways (ASSEMBLE/ADD/abstain) once ADD
   became a real class; binding on addition prompts (0.385
   conditional) is now a co-limit with coverage.
5. Composition step-1 selection (6/60) remains the weakest
   surface; two-step prompts were never trained (by design)
   and the head's confidence there is its lowest.

No speculative Stage 3 is launched. The checkpoint, heads,
dumps and this record are preserved for Andrei's decision.

## 10. Routing recommendation for the conversational build

Do NOT switch the live build to learned-first. The router
remains the only system at 60/60 on every sealed set. What
the evidence does support, per operation:

**Router-first, learned-fallback, evidenced ops only.** Where
the router fires, its answer stands. Where the router
abstains, consult the learned head; accept its answer only
when it answers (confidence ≥ its τ) with an operation from
the evidenced set {DIGIT_AT, WORDS_TO_NUMBER, ASSEMBLE,
COMPOSE, NUMBER_TO_WORDS} — held-out answered precision
16/16, 14/14, 4/4, 4/5, 1/1 respectively. The value family
{PLACE_VALUE, WORTH, EXPAND, ADD_TEN, ROUND_TEN,
MISSING_PART} and ADD stay router-only/abstain: their
held-out answered precision (0/4, 0/3, 3/6) does not earn the
surface. Computed on the held-out set from the recorded
artefacts: router alone 7/240 → router+fallback 47/240
(fallback answered 48, correct 40, wrong-but-PROVEN 8 —
those 8 are the named cost; every fallback answer still
carries execution-only PROVEN, never a correctness claim).
On pool-like traffic (the router's home ground) the rule
changes nothing. Adopting this rule on the live build is a
separate step, on Andrei's decision; nothing live was
changed by this stage.

## 11. Artefacts

Heads: A2a `heads/a2a-s2-heads.txt` sha256
`8aa9b0377d2427eb5045a407dea68625ac9fc9969e414f77f1feec17268a66f0`
(rebuild-identical, §7); s2400 `heads/s2400-s2-heads.txt`
sha256 `0271f306c2e81253034c98d587dceebf67f05bec3947cad1a322a2cd840faa95`.
Candidate model (unchanged from Stage 1): A2a `model.cinf`
sha256 `4b5b9bdb…`. Dumps, labels, per-item results and logs
under `/root/cordon-diagnosis/runs/ctrl2/`. Release
recommendation: unchanged from Stage 1 — do not promote,
deploy or release on this evidence; the conversational
consequence is §10's routing rule, held for Andrei's call.
