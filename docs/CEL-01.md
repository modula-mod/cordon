# MISSION CEL-01 — Cordon Experience Learning engine and 3-arm benchmark

Status: final evaluation complete. All six checkpoints were trained, frozen and hashed **before** `sealed_benchmark.tsv` was generated (checkpoint mtimes 19:34–20:04, sealed file 20:04:54, first sealed eval 20:05:27; box clock, UTC+0). Nothing was retrained and the sealed benchmark was not regenerated for this report.

Engine: 100% pure `.cor` in `cel/` (`cel_world`, `cel_aki`, `cel_ckpt`, `cel_curriculum`, `cel_train`, `cel_eval`, `cel_cli`), built on `foundation/fnd_core.cor`. Model: 5,476,096 parameters (`runs/cel01/cel01_init_5.48m.cfnd`), identical init for every arm. Every arm trained 250 steps, batch 8, S=96, 192,000 tokens.

| Arm | Training mixture |
|---|---|
| A | Language only (english-books) |
| B | 50% language + 50% AKI-verified QA (answer only, no traces), uniform over all 5 stages |
| C | 50% language + 50% AKI-verified CEL traces + graduated curriculum + replay + AKI corrective lessons |

## 1. Headline verdict

**CEL-01 does not show that Arm C (experience traces + curriculum + corrective practice) produces better reasoning than the baselines.** On the sealed benchmark:

- **No arm produced a single valid intermediate-state trace: 0/100 for all six checkpoints, in both QA and CEL prompt modes.**
- **Executable Cordon mini-program correctness (`prog`): 0/20 for all six checkpoints, both modes.**
- **Arithmetic (`arith`): 0/13 and world/ownership (`world`): 0/9 for all six checkpoints, both modes.**
- Exact answers that do occur are concentrated in the `causal` domain, and for Arm B they are almost entirely the model emitting the majority label `bright` (see §4).
- Held-out language loss is **worst for Arm C** on both seeds and best for Arm A on both seeds.
- 100-token generations are not coherent for any arm.

Where Arm C did win: it is the only arm that learned the CEL output *format* (trace ; ... | Answer: ... | Explain: ...), and in CEL-prompt mode it gets more exact answers than B (16 vs 7 on seed 42; 24 vs 8 on seed 137). Where it lost: QA-prompt mode, held-out language loss, grounding/uncertainty, and it never produced a correct trace.

## 2. Evaluation-harness defect found (important)

The official `eval` command reports **exact=0/100 and valid_trace=0/100 for every checkpoint**. That number is not meaningful on its own:

- `fnd_generate` returns `prompt + continuation` (`foundation/fnd_core.cor`, `return prompt + fnd_tok_decode(...)`).
- `cel_cmd_eval` passes that whole string to `cel_aki_score_generation`, whose QA branch takes the first token of the string. The first token is always the prompt's own tag (`[CEL:world]`, `[CEL:arith]`, ...), which is why every `FAILURE_CASE` line says `got=[CEL:world]` etc.
- In QA mode `trace_ok` is hard-coded to `false`, so `valid_trace` can never be non-zero in the default mode.

So the official 0/100 is partly an artefact of the scorer. To get an honest comparison, a separate diagnostic rescorer (`runs/cel01/diag/cel_rescore.cor`, pure `.cor`, not part of the frozen eval) regenerates the same sealed set (seed 20261227, 20 per stage) and the same retention set (val, seed 10043, stages 1–2), with identical decoding (greedy, top_k=1, seed 7, stop at newline, max_new 18 for QA / 48 for CEL), **strips the prompt prefix**, and then applies the same AKI parser. It reports:

- `exact_first_token`: first token of the continuation (the literal QA contract).
- `exact_answer_field`: in CEL mode, the token after `Answer:` (the AKI CEL parser); in QA mode, the token after `Answer:` if the continuation contains one, otherwise the first token. This gives Arm C credit for answers it places in its trace format even when prompted with `Answer:`.

The engine's scorer was **not** modified, and the official eval outputs are kept as produced. The official eval files are `runs/cel01/eval_<arm>_<seed>.txt`; the rescored per-item dumps are `runs/cel01/diag/rescore_<arm>_<seed>.txt`.

## 3. Scoreboard (3 arms × 2 seeds)

Official eval (`cel_cli eval`, default QA mode): exact 0/100, valid_trace 0/100, retention 0/40 for all six checkpoints (see §2).

Held-out language loss and rescored sealed accuracy:

| Checkpoint | heldout_8w | heldout_32w | Sealed exact, QA prompt (answer field) | Sealed exact, CEL prompt (answer field) | Valid trace QA / CEL | Retention S1–S2 QA / CEL (of 40) |
|---|---:|---:|---:|---:|---:|---:|
| A seed 42 | 4.1260 | **3.7536** | 0/100 | 0/100 | 0 / 0 | 0 / 0 |
| B seed 42 | 4.3009 | 3.8460 | **18/100** | 7/100 | 0 / 0 | **9** / 1 |
| C seed 42 | 4.3619 | 3.8934 | 7/100 | 16/100 | 0 / 0 | 3 / **7** |
| A seed 137 | 4.0873 | **3.7548** | 0/100 | 0/100 | 0 / 0 | 0 / 0 |
| B seed 137 | 4.0953 | 3.7820 | **21/100** | 8/100 | 0 / 0 | **6** / 0 |
| C seed 137 | 4.3399 | 3.8836 | 0/100 | **24/100** | 0 / 0 | 0 / 5 |

For Arm C seed 42 QA, first-token exact is 0/100; the 7/100 comes from the `Answer:` field inside its trace-formatted continuation. For all other cells first-token and answer-field counts are equal.

Two-seed means of heldout_32w: A **3.7542**, B 3.8140, C 3.8885. Arm C is +0.134 worse than A and +0.075 worse than B.

### Per-domain sealed exact answers (answer field)

| Checkpoint | mode | world /9 | arith /13 | causal /30 | compose /20 | prog /20 | ground /8 |
|---|---|---:|---:|---:|---:|---:|---:|
| A s42 | QA | 0 | 0 | 0 | 0 | 0 | 0 |
| A s42 | CEL | 0 | 0 | 0 | 0 | 0 | 0 |
| B s42 | QA | 0 | 0 | 18 | 0 | 0 | 0 |
| B s42 | CEL | 0 | 0 | 7 | 0 | 0 | 0 |
| C s42 | QA | 0 | 0 | 7 | 0 | 0 | 0 |
| C s42 | CEL | 0 | 0 | 13 | 3 | 0 | 0 |
| A s137 | QA | 0 | 0 | 0 | 0 | 0 | 0 |
| A s137 | CEL | 0 | 0 | 0 | 0 | 0 | 0 |
| B s137 | QA | 0 | 0 | 16 | 2 | 0 | 3 |
| B s137 | CEL | 0 | 0 | 8 | 0 | 0 | 0 |
| C s137 | QA | 0 | 0 | 0 | 0 | 0 | 0 |
| C s137 | CEL | 0 | 0 | 20 | 4 | 0 | 0 |

By stage (answer field, sealed, 20 per stage): B s42 QA S2 11, S4 7; B s137 QA S2 9, S3 2, S4 10; C s42 CEL S1 6, S3 3, S4 7; C s137 CEL S1 5, S2 9, S3 4, S4 6. Stage 5 is 0 for every checkpoint.

## 4. What the exact answers actually are

The sealed `causal` domain has 30 items whose answers are: `bright` 16, `open` 7, `dark` 2, and 5 counterfactual "who would have" items (Nils/Quinn/Mona/Piotr). Always answering `bright` scores 16/30.

- **B seed 42 QA: 18/30 causal = all 16 `bright` + both `dark`.** It answers `bright` on the lamp items regardless; 0/7 `open`.
- **B seed 137 QA: 16/30 causal = all 16 `bright`**, 0 `dark`, 0 `open`.
- **C seed 42 CEL: 13/30 = 7 `bright` + 6 `open`.** C seed 42 QA: 7/30 = 7 `open`.
- **C seed 137 CEL: 20/30 = 15 `bright` + 5 `open`.**

So Arm C does answer `open` correctly on some door items, which B never does, but its lamp answers are also mostly the frequent label, and the 5 counterfactual "who" items are 0 for every arm.

`compose` (20 items: 7 latch open/closed + 13 "who:colour:number" tuples): C gets 3–4 of the latch items, but the trace contradicts the answer on some of them, e.g. C s137 CEL compose expected `open`, output `S2: 26>30->closed | Answer: open`. The tuple items are 0 for all arms. B s137 QA gets 2 compose.

## 5. Valid intermediate states

0/100 for every checkpoint in both modes (checked per item in the rescore dumps: zero rows with `trace_ok=1`). Arm C emits trace-shaped text, but the states are wrong, repeated, or copied from other templates. Examples (C, CEL prompt):

- prog expected trace `S0: s=42 ; S1: s=49 ; S2: s=56 ; S3: s=63`; C s42 gave `s=26 ; S2: s=4 ; S2: s=43 ; S2: s=12 | Answer: 43`.
- causal expected `S1: power=on,lamp=dark ; S2: lamp=bright`; C s137 gave `switch=on,lamp=bright ; S2: lamp=bright ; S2: switch= Answer: bright` (answer right, trace wrong and missing `S1:`).

## 6. Executable program correctness

`prog` 0/20 for all six checkpoints in both modes. B emits constants (e.g. `26`, `32`); C emits `t years 4.` or trace fragments with wrong numbers (`Answer: 43` for expected 63, `Answer: 19` for expected 126).

## 7. Factual grounding and uncertainty (`ground`, 8 items: 5 CONSISTENT, 2 CONTRADICTION, 1 UNKNOWN)

| Checkpoint | QA CONSISTENT | QA CONTRADICTION | QA UNKNOWN | CEL mode |
|---|---|---|---|---|
| A s42 / A s137 | 0/5 | 0/2 | 0/1 | 0/8 |
| B s42 | 0/5 | 0/2 | 0/1 | 0/8 |
| B s137 | 2/5 | 0/2 | **1/1** | 0/8 |
| C s42 | 0/5 | 0/2 | 0/1 | 0/8 |
| C s137 | 0/5 | 0/2 | 0/1 | 0/8 |

Only B seed 137 in QA mode ever abstained correctly (`UNKNOWN`) or said `CONSISTENT`; it also produced `gold:UNKNOWN` on two CONSISTENT items and nothing on both CONTRADICTION items. With one UNKNOWN item in the sealed set, this is anecdotal. **Arm C never produced CONSISTENT, CONTRADICTION or UNKNOWN**, answering with names or states instead (e.g. `Answer: Bob`, `Answer: open`, `Answer: bag`).

## 8. Skill retention (val split, stages 1–2, 40 items)

Official retention (QA, broken scorer): 0/40 everywhere. Rescored: A 0/0; B s42 QA 9, CEL 1; B s137 QA 6, CEL 0; C s42 QA 3, CEL 7; C s137 QA 0, CEL 5. B retains more in QA mode; C retains more in CEL mode. Neither retains traces (0 valid traces).

Note: the in-training curriculum checks for Arm C reported `s1_retention` of only 0.0–0.2, and stage advances were mostly `ADVANCE_BUDGET` rather than `ADVANCE_MASTERY` (only seed 42 step 240 advanced by mastery). Arm C reached stage 4 on both seeds (replay 264 / corrective 157 on seed 42; replay 236 / corrective 188 on seed 137).

## 9. Multi-seed variance

| Arm | heldout_32w s42 | heldout_32w s137 | abs diff | Sealed best-mode exact s42 | s137 |
|---|---:|---:|---:|---:|---:|
| A | 3.7536 | 3.7548 | 0.0013 | 0 | 0 |
| B | 3.8460 | 3.7820 | 0.0640 | 18 (QA) | 21 (QA) |
| C | 3.8934 | 3.8836 | 0.0098 | 16 (CEL) | 24 (CEL) |

Arm B's language loss varies noticeably across seeds (0.064). Arm C's exact-answer count in CEL mode varies from 16 to 24. Two seeds is too few for significance claims; the direction (A best language, C worst language, no valid traces anywhere) is consistent across both seeds.

## 10. Coherent 100-token responses

None of the 18 raw generations (3 prompts × 6 checkpoints) is coherent. Note that each `RAW_GEN_100` line prints the prompt twice, because the eval prints `p + g` and `fnd_generate` already returns `prompt + continuation`; this is a printing artefact, reproduced verbatim below.

Arm A continues in book prose (seed 137 falls into repeated `CHAPTER XXX. / [Illustration]`). Arm B emits colour/number loops (`32` repeated, `gold:gold:...`). Arm C emits trace fragments with wrong entities, then drifts into broken prose. No generation answers its prompt correctly.

## 11. Raw unedited generations

### A_s42

```text
RAW_GEN_100[narrative]: In the morning, the traveler opened the heavy wooden door andIn the morning, the traveler opened the heavy wooden door and,

read every clad of a question should be very unformed on its clear. There is a beautiful

gentleman, as he was only fortunate to his eyes and reason into her

feelings, and a first unnardy done.

No, he went instantly. Elizabeth could not have some day in talk
RAW_GEN_100[cel_world]: [CEL:world] Mona has orb. Mona gives orb to Nils. Who has orb? Trace:[CEL:world] Mona has orb. Mona gives orb to Nils. Who has orb? Trace:

The Caterpillar, said Holmes, but it was a little case of

the corner of his chair, he had been some days in a lower, and

the coronet-room, as he had been interesting against the case of

the case of a ccultiman excourse she had been in a crime to 
RAW_GEN_100[cel_prog]: [CEL:prog] Execute Cordon: var s=7; for i in 0..3 { s=s+14; } print(s); Output? Trace:[CEL:prog] Execute Cordon: var s=7; for i in 0..3 { s=s+14; } print(s); Output? Trace:

The Caterpillar, said Holmes, that he had been always better

the coronet. As he had been done to say that he had been

     to me, but it was a little smiles of a man who was a very first

     Miss Bingletter Streplied Holmes shall see the c
```

### B_s42

```text
RAW_GEN_100[narrative]: In the morning, the traveler opened the heavy wooden door andIn the morning, the traveler opened the heavy wooden door and,

unless it was into remaining to express her brother and excitement of

the neck way of furnishing her father, and the best of his daughter was a very day

in recollecting herself. Mr. Darcy takess, she came question, wedighting

it was a smallow-drawarded 
RAW_GEN_100[cel_world]: [CEL:world] Mona has orb. Mona gives orb to Nils. Who has orb? Trace:[CEL:world] Mona has orb. Mona gives orb to Nils. Who has orb? Trace:13
Hath red:30
Of green:green:26
Be then gold:13
How now not the gentleman:13
How now not the gentleman:26
How now red:32
How now reast thou live, my lord, to see the
Of thought these s
RAW_GEN_100[cel_prog]: [CEL:prog] Execute Cordon: var s=7; for i in 0..3 { s=s+14; } print(s); Output? Trace:[CEL:prog] Execute Cordon: var s=7; for i in 0..3 { s=s+14; } print(s); Output? Trace:26
32
32
32
32
32
32
32
32
32
32
32
32
32
32
32
32
32
32
32
32
32
3
32
32
32
32
32
3
32
322
32
322
3
```

### C_s42

```text
RAW_GEN_100[narrative]: In the morning, the traveler opened the heavy wooden door andIn the morning, the traveler opened the heavy wooden door and, and, however, I can be talked on

again and deeping again, and serious to exect a simple by the

course of the housekeeper. We have really to my father were a fine, as it not

first servantly expecteduggnor subjoining adddday.

T
RAW_GEN_100[cel_world]: [CEL:world] Mona has orb. Mona gives orb to Nils. Who has orb? Trace:[CEL:world] Mona has orb. Mona gives orb to Nils. Who has orb? Trace: s=19 ; S2: owner=Bob | Answer: Eva | Explain: Eva gave the gem to Eva.
A gentleman, gave the gem to get the boot.
A gentleman, as I cannot know you that you.
A course of your courtake the gentleman,

RAW_GEN_100[cel_prog]: [CEL:prog] Execute Cordon: var s=7; for i in 0..3 { s=s+14; } print(s); Output? Trace:[CEL:prog] Execute Cordon: var s=7; for i in 0..3 { s=s+14; } print(s); Output? Trace: s=12 ; S2: s=4 ; S2: s=26 ; S2: s=22 | Answer: 44 | Explain: Constant step is +14 ; S2: x=26 ; S2: s=19 ; S2: s| Answer: Constant | Ex
```

### A_s137

```text
RAW_GEN_100[narrative]: In the morning, the traveler opened the heavy wooden door andIn the morning, the traveler opened the heavy wooden door and,

with a week, to restraint her justice of reference and his own

proclaims. In promise of a side. May you do not know it before her

that, the good-chair of your health, and the right ground, as a glinningery

corred and led the requ
RAW_GEN_100[cel_world]: [CEL:world] Mona has orb. Mona gives orb to Nils. Who has orb? Trace:[CEL:world] Mona has orb. Mona gives orb to Nils. Who has orb? Trace:

CHAPTER XXX.

[Illustration]

CHAPTER XXX.

[Illustration]

CHAPTER XXX.

[Illustration]

CHAPTER XXIIIIllustractitriumplustrong and the coronday

[I
RAW_GEN_100[cel_prog]: [CEL:prog] Execute Cordon: var s=7; for i in 0..3 { s=s+14; } print(s); Output? Trace:[CEL:prog] Execute Cordon: var s=7; for i in 0..3 { s=s+14; } print(s); Output? Trace:

     CHAPTER XXX.

[Illustration]

CHAPTER XXX.

[Illustration]

CHAPTER XXVIIIIllustration]

CHAPTER XXVIIIIllustanclears the centerious,

     Good-
```

### B_s137

```text
RAW_GEN_100[narrative]: In the morning, the traveler opened the heavy wooden door andIn the morning, the traveler opened the heavy wooden door and, for a man

expression, though to see that we have been walk to say in it,

became very knelt in a great horrible to meeting some first

at the horse of his spirits could, in all the walkind of

lip in their power. Aliceast of himself-wed
RAW_GEN_100[cel_world]: [CEL:world] Mona has orb. Mona gives orb to Nils. Who has orb? Trace:[CEL:world] Mona has orb. Mona gives orb to Nils. Who has orb? Trace:green
Is the business of his soul and shall
And shall be some fluck, as I had been
some soul and shall we shall be still
And some soul of his still, as I pray
the best of your chair, that I had some swell had sptake thee

RAW_GEN_100[cel_prog]: [CEL:prog] Execute Cordon: var s=7; for i in 0..3 { s=s+14; } print(s); Output? Trace:[CEL:prog] Execute Cordon: var s=7; for i in 0..3 { s=s+14; } print(s); Output? Trace:35
35
Is 35
35
And think it not to see you:35
Is not received:25
Is not receiven:25
3
3
So much reden:25
Is my reduty sin this sense of your cred
Is the senseemercess, that it is 
```

### C_s137

```text
RAW_GEN_100[narrative]: In the morning, the traveler opened the heavy wooden door andIn the morning, the traveler opened the heavy wooden door and, it was done to him.

You are coming to the door. One office for the curio. Come, could

I had been not to ready to know and ground, so much more shall

indeed, said Alice; bum! There is the trifirst unkindly struck herself addays, and I was an
RAW_GEN_100[cel_world]: [CEL:world] Mona has orb. Mona gives orb to Nils. Who has orb? Trace:[CEL:world] Mona has orb. Mona gives orb to Nils. Who has orb? Trace: at(Dan)=Alice ; S2: owner=Hugo | Answer: Alice | Explain: Finn gave the cup to Gina.
A closed book is the cup to Greenjoyet
His shallow, but the closupplan, then the book

RAW_GEN_100[cel_prog]: [CEL:prog] Execute Cordon: var s=7; for i in 0..3 { s=s+14; } print(s); Output? Trace:[CEL:prog] Execute Cordon: var s=7; for i in 0..3 { s=s+14; } print(s); Output? Trace: s=18 ; S2: s=18 ; S2: s=18 ; S3: s=31 ; S3: s=18 ; S2: s=25 | Answer: FE | Explain: Finn gave the gem to Explain: Finn plus 118.
His baggave the c
```

## 12. Real failure cases (rescored continuations, sealed)

Arm A (both seeds), every sealed item: the continuation is empty — greedy decoding emits a newline immediately after `Answer:` / `Trace:`. Example: `[CEL:arith] Compute 7 + 7. Answer:` → `` (expected `14`).

Arm B:
- `[CEL:world] Rosa has badge. Rosa gives badge to Quinn. Who has badge?` expected `Quinn`; B s42 → `26`, B s137 → `red`.
- `[CEL:arith] Compute 7 + 7.` expected `14`; B s42 → `30`, B s137 → `15`.
- `[CEL:arith] Compute 14 - 14.` expected `0`; B s42 → `1`, B s137 → `15`.
- `[CEL:prog] ... var s=42; for i in 0..3 { s=s+7; } print(s);` expected `63`; B s42 CEL → `26`.

Arm C:
- `[CEL:world] Rosa has badge. Rosa gives badge to Quinn. Who has badge?` expected `Quinn`; C s42 QA → `s=Bob ; S2: owner=Alice | A`; C s137 QA → `switch=on,lamp=Alice | Ans`; C s137 CEL → `at(Alice)=Alice | Answer: Alice | Explain: Finn gave the cup to Gina.`
- `[CEL:arith] Compute 7 + 7.` expected `14`; C s42 QA → `s=26 | Answer: 12 |`; C s137 CEL → `s=18 ; S2: 26=18=26 | Answer: 18 | Explain: 1 plus 2 equals 1`.
- `[CEL:ground] Facts: Piotr has badge in tower. Question: What color is badge?` expected `UNKNOWN`; C s42 CEL → `switch=bright ; S2: color(book)=lab | Answer: bright | Explain: Painting boo`; C s137 CEL → `S1: color(book)=blue | Answer: blue | ...`.
- `[CEL:prog] Execute Cordon: let x=7; var y=21; y=y+x; if y>33 { y=y-49; } print(y);` expected `28`; C s42 CEL → `t years 4.`; C s137 CEL → `s=18 ; S2: x=18,y=27 ; ... | Answer: 1`.
- Correct-answer-but-wrong-trace: `[CEL:causal] In tower, door is locked. Turning key opens door. Action: turn key. Door state?` expected `open`; C s42 QA → `switch=Cara | Answer: open` (answer right, no valid trace).

The official eval's own `FAILURE_CASE` lines are kept in the eval files; their `got=` field shows the prompt tag because of the scorer defect in §2.

## 13. Integrity checks

- `sha256sum -c runs/cel01/SHA256SUMS_PRE_SEALED.txt` (from repo root): all 13 entries OK (init CFND, 6 × .cel1, 6 × .cfnd).
- `sha256sum -c runs/cel01/SHA256SUMS.txt`: all 14 entries OK (same 13 + `sealed_benchmark.tsv` = `be6b013f6969ad856c13f4681eb6a5f5330d9308c24429a760d21fd00d16abc7`).
- Regenerating the sealed set to a scratch path with default parameters reproduced `sealed_benchmark.tsv` byte-for-byte (100 items, AKI 100/100, split overlaps 0). The sealed file has 100 rows but 82 distinct prompts (some templates repeat).
- The checkpoints are mode 0644, not read-only on disk; "frozen" here means hashed before the sealed benchmark existed and unchanged since (hashes re-verified after all evaluation).

### Exact-resume proof

- `resume_proof_cont.cel1` SHA-256 `afc4dc3513fbf21684e370615249779351a78a2ae21d9a6b0b98ce672696a1a3`
- `resume_proof_split.cel1` SHA-256 `afc4dc3513fbf21684e370615249779351a78a2ae21d9a6b0b98ce672696a1a3`
- `cmp` reports the two files byte-identical.
- `cel_cli compare-ckpt --a resume_proof_cont.cel1 --b resume_proof_split.cel1`: `exact=1 weight_max_diff=0.0 opt_m_max_diff=0.0 opt_v_max_diff=0.0 opt_step=10/10 rng_s=254648196/254648196 stage=1/1 hash_match=1`.
- Control: the halfway checkpoint `resume_proof_half.cel1` (`5e6da3db...aef7f1`) differs from the continuous run (`cmp`: first difference at byte 4133; `exact=0`, opt_step 5/10), as expected.

### Checks and native self-tests

- `cordon check foundation/fnd_core.cor cel/*.cor`: all checks passed (119 declarations, 102 fn).
- `cel_cli self-test`: all 6 native self-tests passed — split isolation 0 overlaps; world generation + AKI positive 350/350; AKI negative rejection 4/4; Cordon mini-VM outputs (21, 49, 32); corrective lesson builder verified; CEL1 round-trip diff 0.0 and 1-bit flip rejected (`integrity_hash_mismatch`).

## 14. Reproduction

```bash
# build (multi-file merge)
./build/cordon build foundation/fnd_core.cor cel/cel_world.cor cel/cel_aki.cor cel/cel_ckpt.cor \
  cel/cel_curriculum.cor cel/cel_train.cor cel/cel_eval.cor cel/cel_cli.cor -o build/cel_cli
# official sealed eval (default QA mode)
OMP_NUM_THREADS=6 ./build/cel_cli eval --ckpt runs/cel01/arm_C_s42.cfnd > runs/cel01/eval_C_s42.txt 2>&1
# diagnostic rescore (strips prompt prefix)
OMP_NUM_THREADS=6 ./cel_rescore runs/cel01/arm_C_s42.cfnd C_s42 > runs/cel01/diag/rescore_C_s42.txt
```

`eval_A_s42.txt` and `eval_B_s42.txt` were produced earlier from the `.cel1` files; evaluating `arm_A_s42.cfnd` reproduced `eval_A_s42.txt` exactly apart from the header line and the VmHWM figure, so the .cfnd and .cel1 weights agree.

## 15. Honest conclusion

CEL-01 delivered a working pure-`.cor` engine: deterministic split-isolated worlds, an independent AKI verifier, CEL1 checkpoints with exact resume, and a 3-arm equal-token benchmark. It did **not** deliver evidence of improved reasoning from experience traces. After 250 steps (192k tokens) on a 5.48M model:

- Arm A keeps language best but never answers a task (emits newline immediately).
- Arm B learns to answer in QA format, but its exact answers are mostly the majority causal label `bright`; it is the only arm with any grounding/abstention hits (seed 137 only).
- Arm C learns the trace output format and, in CEL-prompt mode, answers more causal/compose items exactly than B, including some `open` door items. But it loses to B in QA-prompt mode, has the worst held-out language loss on both seeds, never handles grounding/uncertainty, and — like every arm — produces **zero valid intermediate traces and zero correct program executions**.

Next steps suggested by the evidence: fix the eval scorer to strip the prompt (and score traces in a trace mode), train longer or on more task data, and measure trace validity as the primary CEL metric, since format learning without correct intermediate states is not reasoning.
