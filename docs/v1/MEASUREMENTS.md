# Evidence for the local V1 preview

Measurements from 29 December 2026 on the shared VPS. See [launch instructions and scope](WORKSPACE.md) and [lineage and bootstrap dependencies](LINEAGE.md). The reference checkpoint is a reproducible test selection, with no promotion decision.

## One active lineage

The 19,692,080-parameter Cordon-Inf model continues the compatible, locally trained 138,240-token Model-01 parent. Weights transferred at their original dimensions. AdamW moments restarted once at the beginning of V1. Six layers alternate recurrent delta updates and bounded local attention with RoPE. Width 512, eight heads, MLP width 1,408, window 128, shared BPE-768 input and output weights, FP32. Streaming state is 1,966,112 bytes.

Training source was bc4aa00e3ba4578558740094b86b84aaf6ee3bc9. The original trainer binary SHA-256 is `1c570633e1bb16c59cf5498704dbe5318d3dfa0b1b82947f295f788d28e3f490`. Changes to the compiler, serving and prefill paths came later. The existing job stayed on the original executable.

The two-lane schedule starts with 262,144 language tokens. One lane always keeps prose. The other then uses masked controls three steps out of four with library replay on the fourth. Sequences repeat. The first 128 updates warm up the learning rate to 0.00018 followed by cosine decay toward 0.00003 over 131,072 steps. Gradient norm clipping is 1.0. Training checks for nonfinite values, reserves 32 GiB of free space at checkpoint boundaries and runs under a two-core CPU quota, 5 GiB RAM limit, no swap and low scheduling priority.

| Step 73,728 | Recorded value |
|---|---:|
| Additional processed tokens | 16,037,901 |
| Of those, supervised sequences including prompts | 4,143,117 |
| Total positions contributing to loss | 13,344,570 |
| Training loop time | 36,396.061 s |
| Training CPU time | 16.0138 CPU-hours |
| Throughput including replay | 440.65 tokens/s |
| Trainer peak RSS | 1,055.89 MiB |
| CINF including tokenizer | 78,772,468 bytes |
| Cold held-out NLL on 2,048 tokens | 3.406750 nats/token |
| Unintended memory writes in cold check | 0 |

Loop costs exclude parent training, acquisition, checkpoint I/O and evaluations. The cold check reloads weights and optimizer, checks memory safety, measures 16 independent 128-token windows and strictly grades one diagnostic. This checkpoint missed that question. The complete development suite is a separate run. A lower NLL alone establishes no reasoning ability.

Checkpoint directory `checkpoints/v1/s73728`. SHA-256 of SHA256SUMS.txt is `c85b6ac7d6224e5c587ef4946be39cbf0cf91f3e1012e9ee307499cd027eee3a`. All four entries passed sha256sum verification.

```text
f8a6446f10a84ac99a2f4685f12fa0b1c17a60fcc25f12804dbb95f6677872b8  model.cinf
a83100ac2ad77089318621ef261e2871715ca98a2c7b9e5757c2189a00dbccbd  m.cinf
e62e982c3fa2b97eceaca42eb461b48a9e69e41b7ea6c475ff2cbcf14d8df166  v.cinf
ba89425e53b7ab76a86a321c85f76f7477f8e440a6629b536b321ec3b9a8a87b  cursor.txt
```

The cursor binds the input identity, step, counters and parent hash. The trainer saves at 64, 1,024, 2,048 and every 8,192 steps thereafter, plus a requested pause or final step. Only a successful cold verification advances the pointer. The resume proof compared the next update including both optimizer moments and obtained identical digests.

## Strict RC5 development suite

All 200 mode/item pairs were logged separately. Each column covers ten public development items. The grader considers only the final segment with a required answer marker for thinking. It rejects prompt echoes and incidental numbers. Both neural modes have their full generation budgets. The count of unintended memory writes was zero.

| Mode | A div | B compound | C negation | D Cordon | E memory | Total |
|---|---:|---:|---:|---:|---:|---:|
| Neural only | 0 | 0 | 0 | 0 | 0 | 0/50 |
| Neural with thinking | 0 | 0 | 1 | 0 | 0 | 1/50 |
| Model-01 assisted reference | 0 | 0 | 0 | 0 | 8 | 8/50 |
| V1 default assistant | 7 | 10 | 0 | 0 | 1 | 18/50 |

V1 got 17 answers through execution and one through a verified memory operation. The old strict contract rejects some of the new memory wording, including answers with field names. Scores are unchanged. The suite does not measure document retrieval. The default route does not use a neural fallback. No Stress Point evaluation was run. No general reasoning, model compression or product acceptance claim follows from these numbers.

## Strict suite re-measured at step 81920 (Phase 5, 2026-12-29)

The same public RC5 development battery was re-run against a copy of the
verified step 81920 checkpoint (model.cinf SHA-256
`7511ff1b3d1f94097e7c7cd10987cdafbd064e2fbe996353c0833878a4e4f584`), before
and after the Phase 5 natural-routing changes. Scores were identical in
both runs: neural only 0/50, neural with thinking 1/50, Model-01 assisted
reference 8/50, V1 default assistant 18/50, with zero unintended memory
writes (GATE0=0). The workspace UI capability line cites these step 81920
numbers. Item log: `evidence/p5-eval-s81920-items-2026-12-29.log`; scores:
`evidence/p5-eval-s81920-scores-2026-12-29.log`. Unedited live
conversations against this checkpoint, including a verbatim neural reply,
are in `evidence/unedited-conversations-2026-12-29-p5.txt`. The scripted
product suite now covers 26 turns (eight added for natural-language
routing) and still passes with unintended_mutations=0.

## Practical checks

* All 18 scripted turns passed, including source lines, follow-ups, memory correction and deletion, missing information, integer arithmetic, single-rule logic, a generated Cordon calculation and two restores. These are targeted regression checks using substrings and memory deltas. Additional tests cover denied authority, isolation, local manual search, stale ledger or snapshot, and modified state.
* The local API restored a prior session after restart. Four concurrent retrieval requests all returned HTTP 200 and the right line with zero memory changes. Elapsed times were 14.842, 26.510, 39.009 and 51.118 ms on a serialized worker. Worker peak RSS was 338.66 MiB. This small test does not bound maximum document or compiler memory. Unauthenticated health returned 401, a cookie session mismatch 403 and an unrelated Origin 400.
* The original integrity suite passed 46 checks. Strict grading rejected 17 negative examples. Newline-only generations reached 1,024 and 2,048 tokens. The compiler reached stage 2/3 fixpoint after the carriage-return escape fix. Check 70 passed with its existing migration inventory.
* The earlier step 64 streaming test processed 100,352 input tokens in 273.951 s, with 310.10 MiB peak RSS. A 32-token input took 75 ms to first logits and 256 decode steps measured 313.34 tokens/s. This measures engine speed and state capacity only. It does not measure long-range recall or browser first-token latency. The input optimization skipped unused final-layer work, reducing one 512-token run from 1,811 to 1,391 ms with exact parity on 6,144 sampled logits.

## Capacity and corpus

The target configuration is ten layers, width 896, 14 heads, MLP 2,496 and window 128. It has 100,037,644 independent parameters, 400,150,576 FP32 parameter bytes and 5,734,448 state bytes. A native random initialization calibrated for 8,192 tokens in 74.621 seconds used 132.9 CPU seconds and peaked at 2,855.52 MiB. At 109.78 tokens/s, 1–2 billion tokens would take roughly 105–211 days under this cap, excluding overhead. No 100M checkpoint was retained. No INT8, INT4 or Pandora result is claimed.

| Private input | Stored tokens | SHA-256 |
|---|---:|---|
| runs/cds/library.cds | 49,563,683 | 697268879382cd2f87a67bbcadbb4e3363adafafe68f7d5f33c2c1ac0b112372 |
| runs/cds/prose-v1.cds | 3,875,514 | 2ce263df3de9546db9af5b378e0b1b7d20394c1af817e879cb86fe59189737ed |
| runs/cds/controls.cds | 394,231 | 223e128573cb5e46fe084ea226e4f7f9da68d996d220025e5a24e2e9ad425793 |
| checkpoints/v1/base.cinf | parent | 8e8de439cd391dd405b69e2d14edf378aba3ee34d54660c4b2d1704a9ff7020f |

The total is 53,833,428 stored tokens before replay. The VPS rebuild differs from the original 50,783,119-token desktop archive. See datasets/cds_registry.json and datasets/cds_audit_report.md for background. The tokenizer uses only the existing merge header with digest `0fda5a1b079480553fbb6bb5ed57ccd1e6a2685d260ce6f6932fd20333ef9abc`. Serving reads the embedded CINF table.

The added public-domain source is PleIAs/English-PD train shard 0790, revision `0d451478c7d517a72298431f47bf57aa9c4e0e1e`, rows 95–180 from the pinned 180-row projection `runs/cds/raw/v1-pd.jsonl`, SHA-256 `1dc65bec37a7f130e5964d9217b807cf43fed5a3bdb9c9040875544dae3d957f`. The builder verifies the earlier source prefix, filters 1 KiB pieces using duplicate hashes, quality and PII checks, and screens against public held-out text and development prompts. It admitted 7,783 pieces. The internal Cordon generator uses seed 81013 and 5,120 training examples, with balanced answerable and abstention controls. The 320 validation examples are separate. Deduplication and exact text screens cannot establish semantic independence. No sealed material was inspected and there is no independent sealed-suite overlap certificate.

## Reproduction on a separate checkout

Start with the compiler from [WORKSPACE.md](WORKSPACE.md). Provide the matching private inputs from the table. The corpus builder requires the raw projection and base archive and refuses to replace existing supplements. The public development evaluator only needs the selected frozen directory. Do not copy the operator's private session directory.

```bash
build/cordon build inf/inf_core.cor inf/inf_memory.cor inf/inf_ckpt.cor inf/inf_data.cor inf/inf_exec.cor inf/inf_collab.cor one/one_nodus.cor one/one_data.cor one/one_train.cor one/one_pointer.cor one/one_engine.cor one/one_server.cor one/one_rc5_data.cor dataset/cds_format.cor dataset/cds_import.cor dataset/cds_train.cor one/model01_inputs.cor one/v1/model.cor one/model01_curriculum.cor one/v1/corpus.cor -o build/v1-corpus
build/cordon build inf/inf_core.cor inf/inf_memory.cor inf/inf_ckpt.cor inf/inf_data.cor inf/inf_exec.cor inf/inf_collab.cor one/one_nodus.cor one/one_data.cor one/one_train.cor one/one_pointer.cor one/one_engine.cor one/one_server.cor one/one_rc5_data.cor dataset/cds_format.cor dataset/cds_import.cor dataset/cds_train.cor one/model01_inputs.cor one/v1/model.cor one/model01_assist.cor one/v1/checkpoint.cor one/v1/train.cor -o build/v1-train
build/cordon build inf/inf_core.cor inf/inf_memory.cor inf/inf_ckpt.cor inf/inf_data.cor inf/inf_exec.cor inf/inf_collab.cor one/one_nodus.cor one/one_data.cor one/one_train.cor one/one_pointer.cor one/one_engine.cor one/one_server.cor one/one_rc5_data.cor dataset/cds_format.cor dataset/cds_import.cor dataset/cds_train.cor one/model01_inputs.cor one/v1/model.cor tests/v1_capacity.cor -o build/v1-capacity
build/cordon build inf/inf_core.cor inf/inf_memory.cor inf/inf_ckpt.cor inf/inf_data.cor inf/inf_exec.cor inf/inf_collab.cor one/one_nodus.cor one/one_data.cor one/one_train.cor one/one_pointer.cor one/one_engine.cor one/one_server.cor one/one_rc5_data.cor dataset/cds_format.cor dataset/cds_import.cor dataset/cds_train.cor one/model01_inputs.cor one/v1/checkpoint.cor tests/v1_stream.cor -o build/v1-stream
build/cordon build core/contracts.cor core/ledger.cor core/nodus.cor core/aki.cor core/governor.cor core/mar.cor inf/inf_core.cor inf/inf_memory.cor inf/inf_ckpt.cor inf/inf_data.cor inf/inf_exec.cor inf/inf_collab.cor one/one_nodus.cor one/one_data.cor one/one_train.cor one/one_pointer.cor one/one_engine.cor one/one_server.cor one/one_rc5_data.cor dataset/cds_format.cor dataset/cds_import.cor dataset/cds_train.cor one/model01_inputs.cor one/model01_assist.cor one/v1/checkpoint.cor one/v1/state.cor one/v1/retrieve.cor one/v1/tools.cor one/v1/assistant.cor tests/v1_eval.cor -o build/v1-eval
build/v1-eval 73728
build/v1-stream 64
```

For offline reproduction only, use an empty supplement destination and a separate trainer directory. Keep the two-core limit. The current VPS job is already running. A step pointer and its matching files resume the same lineage. Creating `checkpoints/v1/pause` requests a save and exit.

```bash
umask 077
build/v1-corpus
OMP_NUM_THREADS=2 OMP_WAIT_POLICY=PASSIVE build/v1-train proof 0
systemd-run --scope -p MemoryMax=5G -p MemorySwapMax=0 -p CPUQuota=200% -p CPUWeight=10 -p TasksMax=32 --quiet nice -n 18 ionice -c 3 env OMP_NUM_THREADS=2 OMP_WAIT_POLICY=PASSIVE flock -n checkpoints/v1/lock build/v1-train run 131072
```

## Checkpoint score ledger (CORDON REFINEMENT 01, 2026-12-29)

Canonical human record; machine-readable companion: evidence/scores-ledger.tsv (panel + refresh script read the TSV). Strict RC5 dev battery, x/50, GATE0=0 in all runs below.

| Step | Neural | Neural-think | Tool-assisted (workspace) | Model-01 ref | Model SHA-256 |
|---:|---:|---:|---:|---:|---|
| 81920 | 0 | 1 | 18 | 8 | 7511ff1b3d1f94097e7c7cd10987cdafbd064e2fbe996353c0833878a4e4f584 |
| 90112 | 1 | 1 | 18 | 9 | 7349d926b07569803b2ccb292ac30ff99b27dd0d2edc73ca84f1f9d74d053fed |
| 90163 | 1 | 1 | 18 | 9 | 6cbe9fc77761bfa2002a0d80649eb5395a6734fc6af6ab2dbecca6569384fe38 |

s90163 evidence: evidence/eval-s90163-items.log, evidence/eval-s90163-scores.log, verbatim fixed-prompt samples evidence/samples-s90163.txt (s90112 samples written by the eval watcher). Preview refreshed 81920 -> 90163 on 2026-12-29 via tools/preview-refresh.sh: tool-assisted 18 = 18, no regression. Procedure: docs/v1/PREVIEW-REFRESH.md. Honest read: neural scores remain near-zero (1/50); the tool-assisted score is unchanged; no capability claim follows.
