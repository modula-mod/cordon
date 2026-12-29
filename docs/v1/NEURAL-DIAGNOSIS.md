# Neural diagnosis — why Cordon One V1's neural scores stayed at 0–1/50

Recorded 2026-12-29, against the frozen final V1 checkpoint **s131072**
(manifest SHA-256 `ef1f27923b8cb9b8990b76bb96613ce30b5fa78a9cb71de69d3dd159816c7183`,
model.cinf SHA-256 `bd553a2b6fe1479b90270a778360918db1f7260072119b8424e6907c655bbe03`,
28,481,901 processed tokens). Final strict scores at s131072 (eval-watcher
ledger): **neural 0/50, neural-think 0/50, tool-assisted 18/50, Model-01
reference 8/50** — flat against every earlier checkpoint (0–1 neural from
s81920 onward).

All measurements below were made with one purpose-built tool,
`tools/v1_diagnose.cor` (build line in the appendix), run read-only against
the checkpoint store and corpus shards, sequentially, after the VPS reboot.
Every number cites its evidence log under `docs/v1/evidence/`.

## The one-sentence verdict

**The pipeline, the optimiser and the masking are sound, and the model did
learn — it learned its training distribution almost perfectly, including
how to generate from it and when to abstain. What it never learned is
arithmetic as an operation, and nothing in its training data taught
transferable operations: the strict battery is a family-split
generalisation test, and on genuinely novel values, surfaces and
compositions the model has memorised templates where the skills should
be.** The binding constraint is the supervised data (ten template
families — 0.73% of the *stored* corpus; ~19x replay made those same
blocks ~11% of loss positions, so the exposure was repetition, not
breadth), compounded by digit-wise tokenisation and a
small, thinly-margined training configuration — not a bug.

## Scoreboard separation

Four products are measured independently and this report does not blend
them: **compiler/language correctness** (fixpoint and suites — unchanged,
not re-examined here), **runtime performance** (440→~750 tok/s training,
339 MiB serving — Phase 3 record), **training correctness** (checkpoint
verification, resume parity, masking — re-verified below, sound), and
**model intelligence** (the strict battery and this diagnosis — the
failing scoreboard). The failure is on the fourth board only.

## What the frozen model can actually do (on-distribution)

Measured on train200 — 200 examples drawn from the model's own training
set (first 200 of the 5,120 controls, 20 per family, sealed before the
run; see the overfit section):

| Measure (frozen s131072) | Result |
|---|---:|
| Teacher-forced CE on the 200 (all supervised positions) | **0.0697 nats** |
| Answer-span CE (final answer + EOS positions only) | **0.0684 nats** |
| Greedy exact-answer on the same 200 | **148/200 (74%)** |
| Greedy verbatim completion | 145/200 |
| Abstention on the 20 fact_missing items | **20/20** |
| Over-abstention on answerable items | 0 |

Per family, greedy answers on trained items: code_add 20/20, code_sub
20/20, logic_yes 20/20, logic_no 20/20, fact_present 20/20, fact_missing
20/20 — but fee 11/20, remainder 10/20, discount 6/20, **division 1/20**.
Even memorisation is weakest exactly where computation is required.

On sealed fresh variations of the same templates (var200, different
generator seed, zero prompt overlap): **111/200** — logic 20/20 + 20/20,
facts 20/20, abstention 20/20, code 13–15/20, but **division 0/20, fee
0/20, discount 0/20, remainder 3/20**. Every symbolic/copy behaviour
transfers; every arithmetic behaviour does not.

## Hypothesis 1 — "training never fit the supervised data" — EXCLUDED

Teacher-forced cross-entropy on fixed subsets at ten checkpoints
(controls: answer positions of blocks 0–255, 6,631 positions; book: 64
deterministic library windows; held-out: 16 windows of the never-trained
heldout text). Evidence: `diagnosis-loss-trajectory-2026-12-29.log`.

| Step | Controls CE | Book CE | Held-out CE |
|---:|---:|---:|---:|
| 0 (parent) | 5.176 | 5.281 | 5.703 |
| 8,192 | 0.347 | 3.909 | 4.055 |
| 16,384 | 0.445 | 3.747 | 3.837 |
| 32,768 | 0.448 | 3.615 | 3.626 |
| 49,152 | 0.135 | 3.517 | 3.501 |
| 65,536 | 0.356 | 3.408 | 3.455 |
| 81,920 | 0.476 | 3.366 | 3.340 |
| 98,304 | 0.211 | 3.295 | 3.286 |
| 114,688 | 0.317 | 3.235 | 3.262 |
| 131,072 | **0.059** | 3.223 | 3.244 |

The supervised distribution was fit within the first 8,192 steps and the
final fit is deep (0.059–0.070 nats; most individual train200 examples sit
at ~0.0002 — see the per-example pairs in `diagnosis-tfcheck-2026-12-29.log`).
Two blemishes, neither fatal: controls CE **oscillates** mid-run
(0.13→0.48) instead of settling — the visible symptom of the 2-sequence
effective batch (Hypothesis 5) — and book/held-out CE improve smoothly
and converge together, i.e. the language modelling is healthy and there
is no train/eval leakage signature.

## Hypothesis 2 — masking or label corruption — EXCLUDED

Full audit (`diagnosis-mask-2026-12-29.log`):

- All **5,120** controls archive blocks are byte-identical to freshly
  re-tokenised curriculum examples (0 mismatches); mask alignment is
  consistent in every block (0 inconsistencies): targets are exactly the
  completion tokens plus a final EOS (id 0), predicted from the last
  prompt position onward; prompt positions carry no loss.
- The 224-token cap **never binds**: the longest example is 132 tokens,
  0 examples were rejected at shard build, nothing is truncated anywhere.
- Cross-check by arithmetic: 136,164 answer positions per pass × ~19.05
  passes = 2,593,747 ≈ the s131072 cursor's controls target total
  (targets 23,663,571 − book tokens 21,069,824). The sampler did exactly
  what the code says.
- The masked-CE backward normalises per sequence (scale = 0.5 / active
  positions per lane), so short answers are not gradient-starved by long
  ones; the finite-difference gradcheck for this exact function already
  exists in `one/one_train.cor`.
- Generation-path parity: chunk-forward vs step-token logits at the
  answer boundary agree (same argmax, max |Δlogit| 1.5e-5), and repeated
  teacher-forced evaluation is bit-stable (`diagnosis-tfcheck-2026-12-29.log`).

## Hypothesis 3 — the overfit test (Andrei's protocol) — GENERALISATION, localised to computation

Protocol as specified: 200 fixed training examples; teacher-forced loss
and **exact greedy match** measured separately; fresh variations
**balanced** (20 per family, mirroring the 200), **blinded and sealed by
hash before the run** (train200 `2a1e1566…`, var200 `07d20bab…`,
projval200 `74286c16…`; seal record `diagnosis-overfit-SEAL.txt`; the
binary verifies the var200 hash and byte-exactness of all three sets
against freshly generated references before it will run); abstention
items (fact_missing, 20 per set) scored as their own axis. The 200 does
contain abstention examples — 20 of them (the curriculum's fact_missing
family is 512 of 5,120). Full log: `diagnosis-overfit-2026-12-29.log`;
sets: `diagnosis-overfit-sets/`.

| Stage | Set | TF CE | Verbatim | Answer | Abstain | Over-abstain |
|---|---|---:|---:|---:|---:|---:|
| 0 frozen | train200 | 0.070 | 145 | **148** | 20/20 | 0 |
| 0 frozen | var200 | 0.302 | 107 | **111** | 20/20 | 0 |
| 0 frozen | projval200 | 1.591 | 68 | **75** | 20/20 | 0 |
| 1 (+1,500 @ 1.8e-4) | train200 | 0.035 | 170 | **174** | 19/20 | 0 |
| 1 | var200 | 0.920 | 63 | **66** | 19/20 | 0 |
| 1 | projval200 | 2.042 | 47 | **51** | 10/20 | 0 |
| 2 (+1,500 @ 1e-3) | train200 | 0.282 | 54 | **66** | 18/20 | **18** |
| 2 | var200 | 1.079 | 38 | **56** | 19/20 | 16 |
| 2 | projval200 | 1.565 | 39 | **55** | 16/20 | 18 |

Reading against the decision tree:

- **Not a pipeline/optimiser incapacity.** The frozen model already
  generates 148/200 of its training answers exactly; brief training at
  the run's own LR lifts that to 174/200. It can learn the examples.
- **Not primarily a loss-vs-generation gap on-distribution.** TF CE 0.070
  and greedy 148/200 are consistent; where TF fit is near-perfect,
  generation follows (verified per-example). The loss/generation divorce
  appears **off-distribution** (Hypothesis 4's failure atlas).
- **It is the generalisation branch of the tree**, with a precise
  address: fresh values break only the families whose answers must be
  *computed* (division/fee/discount/remainder: 0–3/20 at stage 0), while
  template, logic, copy and abstention behaviours transfer at 13–20/20.
  More training on the same 200 makes variations **worse** (111→66):
  memorisation trades against the partial generalisation the frozen
  model had. And at 5.5× the run's peak LR the fit itself is damaged
  (174→66) and abstention calibration collapses into over-abstention
  (18 false "I do not know" on answerable items) — a measured stability
  boundary for this configuration.

**Measurement-integrity disclosure.** The first overfit run
(`diagnosis-overfit-run1-INVALID.log`) was invalidated by a bug in this
diagnosis's own probe: the set loader used `collab_split_by`, which trims
whitespace from every field and silently removed the trailing space of
every prompt (`"Assistant: "` → `"Assistant:"`), putting every probe
prompt out of distribution. It was caught by a byte-exactness check
(rtcheck: 200/200 mismatched, exactly one byte each), the loader was
rewritten byte-exact, and the corrected binary refuses to run unless all
three sets verify byte-identical to freshly generated references. The
sealed sets and hashes were never affected. Run 1's stage table is
superseded in full by the table above; its only retained lesson is that
the pipeline fits 200 arbitrarily-formatted examples to 177/200 verbatim,
which the corrected run independently confirms.

## Hypothesis 4 — the eval itself is invalid — EXCLUDED (with two recorded properties)

Evidence: `diagnosis-tok-2026-12-29.log`, code reads, and a failure-shape
classification of the watcher's s131072 item log
(`eval-s131072-items.log`, committed alongside).

- **Format is byte-identical.** Training prompts are built as
  `"User: " + q + "\nAssistant: "` with the completion separate
  (`one/model01_curriculum.cor`); the eval builds the identical string
  (`tests/v1_eval.cor`). Tokenising the eval prompt jointly vs in parts
  gives the identical id sequence (prefix property verified; the
  `<|think|>` suffix encodes identically standalone and joint).
- **Decoding is plain greedy** (argmax, EOS stop, budgets 1024/2048) —
  the same generator the sampler and cold-verify use.
- **The grader is not the bottleneck.** Of the 100 neural generations at
  s131072: 0 echo rejections, 0 right-answers-in-wrong-format, 0
  final-segment exact matches on families A/B. The scores are behaviour,
  not grading artefacts.
- Property 1: the battery is a **family-split generalisation test by
  construction** (train and dev families are disjoint — see the header of
  `one/one_rc5_data.cor`). A score of 0 therefore means "no transfer",
  not "no learning" — and this diagnosis confirms transfer is exactly
  what is missing. The eval measures the right thing.
- Property 2: `<|think|>` and `<|answer|>` are **not special tokens** —
  they are 6 and 8 ordinary BPE fragments respectively (tokeniser probe).
  No defect follows (training and eval treat them identically), but the
  design speaks of tags the tokeniser does not know.

What the model actually does on the dev battery (neural mode, s131072):

- **A/B (arithmetic, novel surface):** correct format, wrong digits —
  terse guesses ("360", "54", "599" for quotients of 12–15); 27/50
  generations are ≤4 tokens. It answers in the shape of arithmetic
  without arithmetic.
- **C (negated logic, novel surface):** format collapse — 4/10 run to
  the 1,024-token cap as book/dialogue text ("A: Hi, I do not know how
  to see a movie tonight…"); its trained logic skill is bound to the
  "Groups X and Y are disjoint" surface and does not fire here.
- **D (unseen code functions):** 8/10 emit the single memorised code
  template verbatim — `fn raise_by(x: i64) -> i64 { return x * 7 + 36; }`
  with random constants — whatever function was requested.
- **E (memory/abstention frame):** no abstention text on any of the 6
  abstention items ("529", "Ahab", "478", book rambles). The abstention
  behaviour exists (20/20 in the Record/locker frame) but is bound to
  that frame.

## Hypothesis 5 — capacity and optimisation — CONTRIBUTING, not primary

Evidence: `diagnosis-optstat-2026-12-29.log`, `one/v1/train.cor`,
`one/v1/model.cor`, `docs/v1/MEASUREMENTS.md`.

- The trained network is the **19,692,080-parameter parent configuration**
  (6 layers, D=512, H=8, MLP=1408, W=128 — asserted in
  `one/v1/checkpoint.cor`), continued from a Model-01 parent that itself
  saw only **138,240 tokens** of prior training. The 100M target config
  (`v1_target()`, L10/D896) was calibration only; no 100M checkpoint was
  ever trained or retained.
- Effective batch is **2 sequences/step** (~150–260 tokens). Gradient
  noise at that batch size is the natural explanation for the controls-CE
  oscillation in Hypothesis 1.
- LR schedule: 128-step warmup to **1.8e-4**, cosine to 3e-5; AdamW
  (β1 0.9, β2 0.95, wd 0.01, global-norm clip 1.0). Final optimiser state
  is healthy (finite, sane magnitudes). But the stability margin is
  thin, measured twice: at LR 1e-3 the overfit fit collapses
  (Hypothesis 3, stage 2). 1.8e-4 sits near the top of the stable range
  for this architecture at batch 2.
- **Tokenisation taxes arithmetic.** With BPE-768/512 merges, every digit
  is its own token ("120" = 3 tokens, "6210" = 4); multi-digit answers
  must be composed digit-by-digit with no multi-digit units, and the
  think/answer tags fragment (above). The model fits its training
  families anyway, so this is a tax, not a wall — but it falls hardest
  on exactly the skill that is missing.
- The context window W=128 is smaller than the longest training examples
  (132 tokens); those rely on the recurrent (delta-rule) layers rather
  than local attention for prompt→answer span. Not implicated in any
  measured failure; recorded for completeness.

## Hypothesis 6 — the supervised data — CONFIRMED, primary cause

Evidence: `one/model01_curriculum.cor`, `one/v1/corpus.cor`,
`one/v1/train.cor` (sampler), cursor counters, Hypotheses 1–3.

- **Scale and share — two different figures, not to be conflated.**
  *Stored corpus share:* controls total 394,231 tokens of 53,833,428
  stored (0.73%). *Training exposure:* by loss positions across the run,
  2,593,747 of 23,663,571 (11.0%) — a far larger share, created entirely
  by replay: from step 1,024, lane 1 draws a controls block 3 steps in
  4, cycling sequentially, so each of the 5,120 blocks is seen
  **~19 times** while book windows are sampled sparsely from 49.5M
  tokens. The 0.73% must never be quoted as the training share, and the
  11.0% must never be mistaken for breadth — it is the same 5,120 blocks
  again and again. That is precisely why curriculum diversity matters:
  exposure was ample; variety was not. The first 1,024 steps (262,144
  tokens) are language-only.
- **Breadth.** The entire supervised universe is **10 template families**
  from one generator (division, remainder, fee, discount, logic_yes,
  logic_no, code_add, code_sub, fact_present, fact_missing), 512 draws
  each, narrow numeric ranges (divisors 17–36, quotients 31–542), names
  from a small synthetic vocabulary. Nothing teaches: direct-form
  arithmetic ("144 / 12"), composition of operations, negated logic,
  code beyond two function templates, or abstention outside the
  Record/locker frame — i.e. nothing teaches the dev battery's families,
  which are disjoint **by design**. The eval did not fail the model; the
  curriculum never attempted the eval's skills.
- **The traces teach a shortcut.** Half of completions are think-format,
  but the rationales state the answer's ingredients rather than compute
  them — the division rationale is literally the factorisation
  "n = d * q + r.", from which the answer can be *read*, not derived. At
  eval the model reproduces wrong-family trace rituals ("Subtotal 275.
  Subtract 27." for a logic question) and then a wrong number. A trace
  that gives away the result trains transcription, not computation.
- Abstention, by contrast, was taught cleanly (one frame, balanced
  present/missing pairs) — and it is the behaviour that transfers best
  within its frame (20/20 on fresh items). That contrast is the
  data-design lesson in miniature: what was taught as a *discrimination*
  generalised; what was taught as *instances* did not.

## Ranked causes

1. **Supervised data breadth and design (H6).** Ten templated families
  cannot build transferable operations; answer-leaking traces actively
  teach the wrong skill for arithmetic.
2. **Computation never formed as an operation (H3/H6).** Division is
  1/20 even on trained instances and 0/20 on fresh ones, while symbolic
  behaviours are at ceiling — the deficit is specific, not global.
3. **Training-configuration contributors (H5).** 19.7M parameters on a
  138K-token parent, batch of 2, thin LR margin — these cap how much
  procedure a broader curriculum could instil, and destabilise what is
  there (CE oscillation; 1e-3 collapse).
4. **Tokeniser fragmentation (H5).** Digit-wise numbers and fragmented
  control tags tax every arithmetic answer and the think/answer format.

Excluded with evidence: masking/label corruption (H2), eval invalidity
(H4), optimiser/pipeline incapacity (H1, H3 stage-1), and any
loss-vs-generation defect on-distribution (H3 stage-0).

## Remediation plan (ranked; the continuation stays held until Andrei decides)

1. **Rebuild the supervised curriculum around operations, not
   instances.** Arithmetic as procedure: direct and word forms of the
   same skill, multi-digit work with traces that *carry out* the
   computation (partial products, borrowing, long-division steps) and
   never state the result before deriving it; numeric ranges widened by
   orders of magnitude; composition (two/three operations); negated and
   contrapositive logic across many surfaces; code synthesis across
   dozens of function shapes; abstention across many frames (missing
   fact, unintroduced entity, insufficient information, deleted fact).
   Keep the family-split discipline — certify on held-out families,
   train on a broad union. Corpus v2's direction (instruction/dialogue
   share rising to ~20.8%) is compatible, but template diversity matters
   more than share.
2. **Adopt the early-learning gate (below) before any long run.** A
   candidate recipe must pass the sealed 200/200 protocol on a short
   calibration training before a full run is authorised — the gate this
   diagnosis used, run *before* the 21 hours, not after.
3. **Stabilise the configuration.** Gradient accumulation to ≥16
   sequences per step; LR ≤ 2e-4 for this architecture family until
   stability is re-measured at the larger batch; per-domain loss logging
   (controls vs book) in-run so oscillation is visible while it happens.
4. **Tokeniser v2 for any retrain:** multi-digit number tokens (or
   fixed-width digit grouping) and true special tokens for
   `<|think|>`, `<|answer|>` and EOS.
5. **Scale last.** Train the calibrated larger configuration only after
   the gate passes at small scale. (Andrei's standing order: fix the
   learning problem before scaling beyond ~20M parameters.) Scaling this
   curriculum would only memorise it faster.
6. **Ledger hygiene.** Add the in-distribution generation check
   (train200-style: greedy exact-match on trained items + sealed
   variations) to every future checkpoint's ledger row, so "fits",
   "generates" and "generalises" are never conflated again — and keep
   the four scoreboards (compiler, runtime, training, intelligence)
   separately reported, as here.

## Minimal Intelligence Certification

No future Cordon model is promoted, previewed as "the model", or used to
justify a larger run until it passes this certification, **neural-only**
(no tools, no retrieval, no memory writes), under frozen evaluation with
no leakage. The certification measures model intelligence only; compiler
correctness, runtime performance and training correctness keep their own
gates and are never blended into this verdict.

**The four tests (separately measured, separately passed):**

1. **Memorisation** — greedy exact-answer ≥ **95%** on a 200-item probe
   of trained instances (the train200 protocol). Proves the pipeline can
   store behaviours at all. (s131072 today: 148/200 = 74% — would fail.)
2. **Generalisation** — greedy exact-answer ≥ **80%** on the sealed
   certification set (below), with **no family below 50%** and the
   arithmetic families ≥ 60% (the proven weak point gets a named floor).
3. **Coherent generation** — ≥ **95%** of certification generations
   terminate by EOS inside budget, with zero prompt echoes and no
   runaway loops, measured mechanically over the same runs. (s131072
   today: family C alone puts 4/50 generations at the token cap.)
4. **Calibrated abstention** — abstention-expected items answered with a
   refusal ≥ **85%**, **and** over-abstention on answerable items ≤
   **5%**. Both failure shapes are bounded: answering everything and
   abstaining on everything are different diseases (the stage-2 overfit
   produced 18 false abstentions — calibration is a real axis, not a
   formality).

**The certification set.** The headline milestone — a small Cordon model
at the 40/50 level (80%) on genuinely unseen, appropriately designed
tasks, neural-only, frozen, leakage-free, **repeatedly** — is adopted,
with one correction: **50 items is too few to certify on.** One item is
2 points; at 80% the 95% binomial interval on n=50 is ±11 points, and a
10-item family can read 0/10 or 10/10 on noise alone (this diagnosis
needed per-family resolution to find division at 0/20 — a 10-item family
could not have convicted it). The certification set is therefore
**400 items per form**, balanced across families (~40 per family,
~15% abstention-expected): at n=400 the interval at 80% tightens to
±3.9 points, and a family whose true rate is ≤10% passes a 50% floor
with probability under 0.1%. 400 is the smallest round size that makes
both the overall bar and the family floor statistically meaningful, and
it costs minutes of greedy evaluation. **"Repeatedly"** means passing
on **three independently sealed parallel forms** (A/B/C — disjoint item
sets, same generator discipline, hashes sealed before the candidate is
finalised), not re-running one set: greedy decoding is deterministic,
so repetition only means something across forms.

**Gate flow.** Early-learning gate (remediation item 2: the sealed
200/200 overfit protocol on a short calibration run — fit ≥95%,
variations ≥60% with no zero family, abstention ≥90% / over-abstention
≤5%) → full training authorised → checkpoint frozen and verified →
certification on the frozen checkpoint → only then promotion decisions.
A model that fails certification is a research result, not a release —
which, by Andrei's adopted release definition, is the honest status of
V1: genuinely useful as a harness with tools (18/50 assisted, Pandora,
memory), not yet an intelligence anyone should rely on neurally.

## Appendix — method and reproducibility

- Tool: `tools/v1_diagnose.cor` (this branch). Build:
  `build/cordon build inf/inf_core.cor inf/inf_memory.cor inf/inf_ckpt.cor inf/inf_data.cor inf/inf_exec.cor inf/inf_collab.cor one/one_nodus.cor one/one_data.cor one/one_train.cor one/one_pointer.cor one/one_engine.cor one/one_server.cor one/one_rc5_data.cor dataset/cds_format.cor dataset/cds_import.cor dataset/cds_train.cor one/model01_inputs.cor one/v1/model.cor one/model01_curriculum.cor one/v1/checkpoint.cor tools/v1_diagnose.cor -o build/v1-diagnose`, run from a workspace containing `checkpoints/v1/`, `runs/cds/` and `datasets/eval/`.
- Loss subsets are fixed and deterministic: controls blocks 0–255
  (answer positions only), library prose windows via the trainer's own
  sampler formula (64 windows), held-out windows 0–15 × 128 tokens.
- Overfit protocol: fresh AdamW, the trainer's own `v1_update` path
  (masked CE, wd 0.01, clip 1.0), sequential pack cycling, phase A
  1,500 steps @ 1.8e-4 (the V1 peak LR), phase B 1,500 steps @ 1e-3
  (stability probe). In-memory only; no checkpoint was written or
  modified; the frozen s131072 is untouched.
- Caveats: projval200 (the project's own validation split) uses larger
  number magnitudes than training (serials ≥ 10,000), so its lower
  scores mix magnitude shift with generalisation; var200 is the clean
  like-for-like measure. Teacher-forced CE values are means over the
  stated fixed subsets, not whole-corpus figures. The trainer's own
  per-step loss log did not survive the VPS reboot (volatile journal);
  the trajectory here is reconstructed from checkpoints, which is the
  split (controls vs book) the battery required in any case.
- No training beyond the bounded overfit test was launched. The corpus
  v2 continuation remains **held** by Andrei's 2026-12-29 order.
