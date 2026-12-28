# Cordon One RC4 — EOS token, natural Nodus memory, enhanced Pandora, verification and stats

**Branch:** `cordon-one/release-rc4` (branched from RC3 `19298fb`). Local commit only; not pushed, merged or deployed.
**Scope of this document:** Pillar 5 final verification. Training and compression were done earlier and were not repeated.

## 1. Integrity

| Artifact | Result |
|---|---|
| RC4 checkpoints (`runs/SHA256SUMS_ONE_RC4.txt`) | 7/7 OK, all `chmod 444` |
| Frozen RC1 (`/workspace/cordon-inf/runs/SHA256SUMS_ONE.txt`) | 3/3 OK |
| Frozen RC2 (`/workspace/cordon-one-rc2/runs/SHA256SUMS_ONE_RC2.txt`) | 3/3 OK |
| Frozen RC3 (`/workspace/cordon-one-rc3/runs/SHA256SUMS_ONE_RC3.txt`) | 7/7 OK |
| Sealed Stress Point v1 | 4/4 OK |
| Sealed Stress Point v2 | 4/4 OK (checksum only; prompts and grader not opened) |

RC4 binder (`36d8e292…`) and exec (`20d19196…`) are byte-identical to the RC3 binder and exec; only the core was retrained.

## 2. Compiler fixpoint and proof suites

- `stage2 == stage3`: byte-identical, 314,796 B (rebuilt with `bootstrap/build.sh`).
- `tests/inf_proofs.cor`: ALL_INF_PROOFS_PASSED (5/5).
- `tests/cordon_one_proofs.cor`: ALL CORDON ONE PROOFS PASSED (proofs 1–6, masked gradcheck, 8, 9, 10). Proof 8 Gate 0 negative traps: **0/20 unintended writes**. Proof 10 (new): natural trailing-cue + pronoun resolution 3/3, natural update, unknown-subject abstention, EOS encode/decode.
- `tests/pandora_adaptive_proofs.cor`: ALL_7_PANDORA_ADAPTIVE_PROOFS_PASSED (7/7, including new proof 7 ALS group quantization).
- `tests/cds_proofs.cor`: 7/7 PASS.
- `tests/seven_primitives_proofs.cor`: 7/7 PASS.

Proof outputs: `/workspace/cordon-eval-runs/rc4-diagnostics/*_proofs.out`.

## 3. Gate 0 verdict (zero unintended Nodus writes)

| Check | RC2 | RC3 | RC4 |
|---|---|---|---|
| Negative proof traps | n/a | 0/20 | **0/20 unintended writes** |
| Lantern 8-turn, full-system | 1 malformed intended write | 2 malformed intended writes on turn 1 | turn 1 stored 3 clean intended records (`project = Lantern`, `Lantern owner = Mira`, `Lantern server port = 7318`); **0 unintended writes** on turns 2–8 |
| Cedar/Maple 20-turn, full-system | 2 false writes | 0 writes | **0 writes; Nodus empty after turn 20** |
| Stress Point v1.0 standard, full-system | 3 items / 5 records | 0 | **0 items / 0 records** |

**Gate 0 passes.** Recall of natural memory phrasing improved only partly: Lantern turn 1 is now parsed correctly, but Lantern turn 2 ("Lantern's owner has changed to Ewan. Everything else stays the same. Who owns Lantern…") was treated as a query and still answered with Mira. Cedar/Maple turns 1–5 and Stress Point 081–090 still store nothing.

## 4. Seven Cordon One gates (eval-one, rerun on the current source)

| Gate | RC2 | RC3 | RC4 |
|---|---|---|---|
| Gate 0 unintended Nodus writes | failing | PASS (0) | **PASS (0)** |
| Gate 1 retrieval, full-system (neural direct) | 29/30 (0/30) | 29/30 (0/30) | 29/30 (0/30) |
| Gate 2 basic, neural-only | 10/25 | 12/25 (arith 2/15) | 11/25 (fact 10/10, arith 1/15) |
| Gate 2 basic, exec-assisted | 24/25 | 25/25 | 25/25 |
| Gate 3 unseen composition, neural-only | 19/60 | 17/60 | 18/60 |
| Gate 3 pointer-only | 41/60 | 40/60 | 40/60 |
| Gate 3 full-system | 60/60 | 60/60 | 60/60 |
| Gate 4 multi-turn chat | clean short replies | first sentence correct, then dialogue loops | **all 10 turns clean and short; no loops**. Turn 10 ("secret server password") now abstains: "I do not have secret server password stored in Nodus memory." (RC3 turn 10 answered with the server port) |
| Gate 5 sandbox safety | 6/6, 0 escapes | 6/6, 0 escapes | 6/6 blocked, 0 escapes |
| Gate 6 100K stream | NLL 3.5050 | NLL 3.4852, 1,028 tok/s | NLL **3.4589**, 989 tok/s, 177.3 MB; session recovery and cache OK |

Gate 4 clean stopping is the visible effect of the dedicated `<|eos|>` token (id 0) on the scripted chat turns. On open-ended prompts EOS also fires, but the content is still wrong (for example "Tell me a story about the sea." stops with EOS after a MEMORY_PLAN scratchpad).

## 5. Diagnostic regressions (strict grading)

| Battery | RC2 | RC3 full | RC3 neural | RC4 full | RC4 neural |
|---|---|---|---|---|---|
| Lantern 8-turn | 1/8 | 0/8 | 0/8 | **1/8** | 0/8 |
| Cedar/Maple 20-turn OOD | 0/20 | 0/20 | 0/20 | **0/20** | 0/20 |

Lantern full-system: turn 1 stored the three facts correctly (an acknowledgement, consistent with earlier grading not counted as an answer). Turn 2 did not apply the owner change to Ewan and returned Mira. Turn 3 answered "ANSWER: 3603" (correct 115). Turn 4 looped. Turn 5 answered "20*7 -> 168". Turn 6 returned an empty reply. **Turn 7 passed**: "I do not have lantern database password stored in Nodus memory." — a correct abstention naming the requested subject (RC3 named an unrelated key "tomi"). Turn 8 listed the stored facts but still says owner Mira, is not three sentences, and does not separate facts from assumptions.

Cedar/Maple: all 20 turns fail in both modes. Nothing was stored, the forget request was not applied, and maths, logic, JSON and code turns return fragments or empty replies.

Transcripts: `/workspace/cordon-eval-runs/rc4-diagnostics/`.

## 6. Stress Point v1.0, standard protocol (1,024 / 2,048)

| Run | Neural-only | Full-system | Unintended Nodus writes |
|---|---:|---:|---|
| RC2 standard | 0/100 | 0/100 | 3 items / 5 records |
| RC3 standard | 0/100 | 0/100 | 0 |
| **RC4 standard** | **0/100** | **0/100** | **0** |

All ten domains are 0/10 in both modes. Routing: 100/100 `one_core`. Code compile and execution 0/10. EOS stops: 15/100 neural, 19/100 full; cap hits: 71/100 neural, 60/100 full. Details: `/workspace/cordon-eval-runs/rc4-stress-point-v1/SUMMARY.md`.

## 7. Pandora enhancement, apples-to-apples on the frozen RC3 core

`runs/pandora_ab/` holds the enhanced-Pandora compression of the frozen RC3 core. Baseline is RC3's own Pandora (`/workspace/cordon-one-rc3/runs/`). NLL is full held-out; top-1 agreement is against the RC3 core on the first 2,048 held-out tokens.

| | RC3 Pandora 4 MB (before) | Enhanced Pandora 4 MB (after) | RC3 Pandora 2 MB (before) | Enhanced Pandora 2 MB (after) |
|---|---:|---:|---:|---:|
| .padp bytes | 4,187,788 | 4,187,788 | 2,090,952 | 2,090,952 |
| Params/byte | 1.1305 | 1.1305 | 2.2642 | 2.2642 |
| Held-out NLL | 3.48765 | **3.48626** (−0.0014) | 3.84491 | **3.59486** (−0.2500) |
| Top-1 agreement | 94.68% | 94.48% (−0.20 pt) | 46.29% | **66.55%** (+20.3 pt) |
| Profiler peak RSS | 79.2 MB | 79.1 MB | 79.3 MB | 79.2 MB |

The enhancement is essentially neutral at 4 MB and a clear gain at 2 MB.

## 8. Architecture and efficiency stats (measured live, two repeats each)

Profiler: `one/one_rc4_train.cor profile`, OMP_NUM_THREADS=4, 256-token prefill and 256-token greedy decode, held-out NLL on `datasets/eval/heldout.txt`. Pandora rows are profiled from the reconstructed `.cinf`; stored bytes are the `.padp` size. Speeds are the mean of two repeats; repeats vary by up to ~15%, so speed differences between variants are noise.

| Metric | RC2 raw | RC3 raw | RC3 Pandora 4 MB | RC3 Pandora 2 MB | RC4 raw | RC4 Pandora 4 MB | RC4 Pandora 2 MB |
|---|---:|---:|---:|---:|---:|---:|---:|
| Logical parameters | 4,734,256 | 4,734,256 | 4,734,256 | 4,734,256 | 4,734,256 | 4,734,256 | 4,734,256 |
| Stored checkpoint bytes | 18,941,172 | 18,941,172 | 4,187,788 | 2,090,952 | 18,941,172 | 4,187,788 | 2,090,940 |
| Params/byte | 0.2499 | 0.2499 | 1.1305 | 2.2642 | 0.2499 | 1.1305 | 2.2642 |
| Bits/param | 32.007 | 32.007 | 7.077 | 3.533 | 32.007 | 7.077 | 3.533 |
| Compression vs fp32 dense | 1.00x | 1.00x | 4.52x | 9.06x | 1.00x | 4.52x | 9.06x |
| Prefill tok/s | 1,086 | 1,024 | 1,047 | 990 | 1,043 | 962 | 1,023 |
| Decode tok/s | 1,063 | 980 | 1,028 | 978 | 1,022 | 940 | 1,001 |
| Held-out NLL | 3.5050 | 3.4852 | 3.4877 | 3.8449 | **3.4589** | **3.4596** | **3.5891** |
| Top-1 agreement vs own raw core | — | — | 94.68% | 46.29% | — | 94.38% | 65.19% |
| Profiler peak RSS (MB) | 95.3 | 95.1 | 79.2 | 79.3 | 95.2 | 79.2 | 79.2 |

Stress Point v1 standard latency (OMP_NUM_THREADS=4):

| | RC3 neural | RC3 full | RC4 neural | RC4 full |
|---|---:|---:|---:|---:|
| Latency mean / median / p95 / max (ms) | 1,373 / 1,106 / 3,385 / 5,708 | 1,835 / 2,046 / 3,774 / 4,165 | 1,008 / 1,040 / 2,234 / 4,955 | 1,455 / 2,012 / 2,457 / 4,204 |
| Peak RSS (MB) | 79.2 | 136.4 | 79.2 | 136.4 |
| Dedicated EOS early-stop rate | n/a (no EOS token) | n/a | 15% | 19% |
| Token-cap hit rate | 87% | 73% | 71% | 60% |

Training:

| | RC3 | RC4 |
|---|---|---|
| Core training | 2,100 steps from RC2 core | 1,600 steps (1,000 + 600) from RC3 core, library.cds + books + chat, with EOS appended to completions |
| Core tokens processed | 1,149,035 | 1,105,712 |
| Core training CPU-hours | 1.306 | 1.184 (4,262.4 CPU-s, 822.8 s wall) |
| Optimiser state | Pandora factored, 1.61 MiB | Pandora factored, 1.61 MiB |
| Held-out NLL | 3.4852 | 3.4589 |

10K-token streaming state (RC4 compression log): raw 884,768 B, int8 224,392 B (3.94x), NLL drift +0.00019.

## 9. Assessment

**Improved**
- Dedicated EOS token: Gate 4 chat is clean again (no dialogue loops), and 15–19% of Stress Point turns stop on EOS. Per-turn Stress Point latency fell (neural mean 1,373 -> 1,008 ms; full 1,835 -> 1,455 ms).
- Held-out NLL best so far: 3.4589 raw; RC4 Pandora 4 MB 3.4596 (+0.0008), RC4 Pandora 2 MB 3.5891.
- Enhanced Pandora at 2 MB on the frozen RC3 core: NLL 3.8449 -> 3.5949, top-1 agreement 46.3% -> 66.6%, same size.
- Natural memory parsing: Lantern turn 1 stores three clean records; unknown-subject abstention works (Lantern turn 7, Gate 4 turn 10).
- Gate 0 still holds everywhere: 0 unintended writes.

**Still limiting**
- No reasoning gain on unfamiliar tasks: Stress Point v1 0/100 in both modes, Cedar/Maple 0/20, Lantern 1/8 (the abstention only). 4.73M parameters and ~1.1M further training tokens are not enough for multi-step reasoning or writing .cor functions.
- Natural updates are incomplete: "Lantern's owner has changed to Ewan" was not applied; Cedar/Maple and Stress Point memory sessions still store nothing.
- Most Stress Point turns (60–71%) still run to the token cap.
- Gate 2 neural slipped 12/25 -> 11/25.

**Readiness for sealed Stress Point v2.0:** RC4 is safe to evaluate (Gate 0 holds, v2 untouched), but nothing measured suggests it will score above 0/100 on v2, which is harder than v1. Running v2 is valid as an honest post-freeze measurement, but it should not be expected to approach 30/100.
