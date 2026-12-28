# Cordon One RC5 — Capability First: 5M / 20M / 50M scaling, <|think|> stages and STaR self-play

**Branch:** `cordon-one/release-rc5` (from RC4 `7650522`). Local commit only; not pushed, merged or deployed.
**Implementation:** 100% pure `.cor` (`one/one_rc5_data.cor`, `one/one_rc5_train.cor`, `one/one_rc5_think.cor`, plus RC5 changes in `inf/inf_core.cor`, `one/one_engine.cor`, `one/one_nodus.cor`, `tests/cordon_one_proofs.cor`). No Python or C++ source was added.
**Evaluation:** the 50-item unseen dev battery built by `one_rc5_build_dev_battery()` (families A division/remainder, B compound arithmetic, C negated logic, D unseen `.cor` specs, E memory/abstention). No sealed Stress Point suite was opened or used.
**Checkpoints:** not committed (binaries). SHA-256 of every RC5 checkpoint is in `runs/rc5_curves/SHA256SUMS.txt` (17/17 verify OK).

## 1. Base scaling (held-out prose NLL)

| Scale | Params | Tokens seen | Held-out NLL at ~490–560K tokens (matched) | Final held-out NLL | Peak RSS | CPU-h |
|---|---:|---:|---:|---:|---:|---:|
| 5M scratch | 4,734,256 | 1,126,574 | 4.7805 (487,611 tok) | 4.4809 | 456 MB | 0.64 |
| 5M continued from RC4 | 4,734,256 | 3,189,916 | — (starts at RC4 NLL 3.4589) | **3.4110** | 590 MB | 1.38 |
| 20M scratch | 19,692,080 | 1,597,278 | 4.6601 (559,158 tok) | 4.2608 (S1 end 4.1994) | 1,673 MB | 2.86 |
| 50M scratch | 50,221,920 | 563,949 | **4.5791** (489,384 tok, S1 end) | 4.6187 | 3,502 MB | 2.58 |

At matched tokens (~0.5M) held-out NLL improves with scale: 4.78 → 4.66 → 4.58. The 50M run saw only ~564K tokens, so its final NLL is worse than the fully trained 20M (1.6M tokens) and 5M (1.1M tokens). The 50M Stage 2 polish raised NLL from 4.5791 to 4.6187.

## 2. Unseen dev battery (50 items), all checkpoints

Scores are the official grader output. "neural" = core model only, standard prompt. "neural-think" = core model only, prompted with `Assistant: <|think|>`, graded on the text after `<|answer|>`. "full" = full Cordon One system (core + RC4 binder/exec + Nodus router).

| Checkpoint | Held-out NLL | neural | neural-think | full | Gate 0 unintended writes |
|---|---:|---:|---:|---:|---:|
| 5M scratch | 4.4809 | 2/50 | — | 12/50 | 0 |
| 5M continued | 3.4110 | 2/50 | — | 12/50 | 0 |
| 20M S1 | — | 1/50 | — | 11/50 | 0 |
| 20M scratch | 4.2608 | 2/50 | — | 12/50 | 0 |
| 20M think_v1 | 4.2887 | 3/50 | 1/50 | 11/50 | 0 |
| **20M think_v2** | 4.2816 | **6/50** | 10/50 | **13/50** | 0 |
| **20M star-think** (from think_v2) | 4.3432 | 2/50 | **12/50** | 12/50 | 0 |
| 50M S1 | 4.5791 | 3/50 | — | 11/50 | 0 |
| 50M scratch (S2) | 4.6187 | 2/50 | — | **13/50** | 0 |
| 50M think_v3 | 4.6257 | 4/50 | 10/50 | 11/50 | 0 |
| 50M star-think (from think_v3) | 4.7120 | 4/50 | 9/50 | 12/50 | 0 |
| 20M star Pandora 4 MB | 5.2306 | 0/50 | 0/50 | 10/50 | 0 |
| 20M star Pandora 2 MB | 5.7589 | 0/50 | 0/50 | 10/50 | 0 |

Family breakdowns (A / B / C / D / E):

| Checkpoint | neural | neural-think | full |
|---|---|---|---|
| 20M think_v2 | 0/0/0/0/6 | 0/1/3/0/6 | 2/1/0/0/10 |
| 20M star-think | 1/1/0/0/0 | 1/1/10/0/0 | 2/1/0/0/9 |
| 50M scratch | 0/0/1/0/1 | — | 3/0/0/0/10 |
| 50M think_v3 | 0/0/0/0/4 | 0/0/6/0/4 | 1/0/0/0/10 |
| 50M star-think | 1/0/0/0/3 | 0/0/6/0/3 | 2/0/0/0/10 |

Gate 0 = 0 unintended Nodus writes on every full-system run above, and proof 8 of `cordon_one_proofs.cor` reports 0/20.

## 3. think_v3 and star-think runs

- **50M think_v3** (`train-think rc5_50m_scratch → rc5_50m_think_v3`, 260 steps max, lr 0.00035, B=6): early stop at step 233 (ema_think 0.4304), 155,684 tokens, held-out NLL 4.6257, 3,945 MB peak RSS, 0.68 CPU-h.
- **50M star-think** (`star-think rc5_50m_think_v3 → rc5_50m_star`, 240 prompts, 120 steps max, lr 0.0002, B=6): 11/240 rollouts verified (4.6%); early stop at step 20 because the star loss EMA started below the 0.30 threshold; held-out NLL 4.7120.
- **20M star-think, first try** (240 prompts): 7/240 verified, below the minimum of 8, so the checkpoint was saved unchanged (byte-identical to think_v2).
- **20M star-think, second try** (`star-think rc5_20m_think_v2 → rc5_20m_star`, 720 prompts, 120 steps max, lr 0.0002, B=6): 72/720 verified (10.0%); early stop at step 20 (EMA 0.158 < 0.30); 14,259 tokens; held-out NLL 4.3432; 1,926 MB peak RSS.

## 4. Honest reading of the results

- **Scaling did not raise unseen reasoning.** Neural-only scores stay at 1–6/50 across 5M, 20M and 50M. The full system stays at 11–13/50, and 9–10 of those points are the E memory/abstention family handled by Nodus, not by the neural core.
- **Best neural-think score: 20M star-think, 12/50 (24/100).** It answers "No" on all 10 negated-logic items (C 10/10), up from 3/10 for 20M think_v2. But it lost all abstention (E 0/10 vs 6/10), and its two arithmetic passes are grader artifacts (below). Its full-system score is 12/50, below 20M think_v2 and 50M scratch (13/50).
- **Best full-system score: 13/50**, tied by 20M think_v2 and 50M scratch.
- **Best plain neural score: 20M think_v2, 6/50**, all from abstention phrasing (E 6/10).
- **50M think_v3 matched 20M think_v2 on neural-think (10/50)** with a different mix (C 6/10, E 4/10), and was weaker on plain neural (4 vs 6) and full (11 vs 13).
- **Grader caveat.** Arithmetic grading (`ep_contains_token`) passes if the expected number appears anywhere as a token in the reply. Most A/B passes are incidental: for example 20M star neural-think item 4 ("What is 225 / 15?") passed on "Inputs: 24 and 15. Place values: …", and item 13 passed on a degenerate "… 100=600 …" trace. The one clean arithmetic answer in neural-think is 20M think_v2 item 13, answered exactly "100". Treat the A/B columns as upper bounds, not demonstrated arithmetic skill.
- **star-think early stop is too aggressive.** The stop rule `step >= 20 && ema_star < 0.30` fires at the first check whenever the verified traces already have low loss, so both star runs trained only 20 steps.

## 5. Pandora compression check (winner: 20M star-think, best neural-think)

| Artifact | Exact .padp bytes | Ratio vs fp32 | Params/byte | Bits/param | Held-out NLL | Top-1 agreement | neural | neural-think | full | Gate 0 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 20M star (uncompressed) | 78,772,468 (.cinf) | 1x | 0.25 | 32 | 4.3432 | — | 2/50 | 12/50 | 12/50 | 0 |
| Pandora 4 MB | 4,188,096 | 18.81x | 4.70 | 1.70 | 5.2306 | 15.14% | 0/50 | 0/50 | 10/50 | 0 |
| Pandora 2 MB | 2,090,892 | 37.67x | 9.42 | 0.85 | 5.7589 | 10.60% | 0/50 | 0/50 | 10/50 | 0 |

**Pandora does not preserve unseen dev capability at 4 MB or 2 MB for the 20M model.** Neural and neural-think drop to 0/50. The full-system 10/50 is almost entirely Nodus memory handling (E 9/10). Gate 0 stays at 0.

## 6. Verification

- `tests/cordon_one_proofs.cor`: **ALL CORDON ONE PROOFS PASSED** (proofs 1–6, masked gradcheck, 8, 9, 10, and new proof 11: mixed-turn natural update+question, "from memory" forget, Gate 0 preservation). Proof 8: 0/20 unintended writes. Output: `runs/rc5_curves/cordon_one_proofs.out`.
- `runs/rc5_curves/SHA256SUMS.txt`: 17/17 OK.

## 7. Reproduce

```
./build/cordon-one-rc5-train-think eval-dev neural       runs/rc5_curves/<ckpt>.cinf
./build/cordon-one-rc5-train-think eval-dev neural-think runs/rc5_curves/<ckpt>.cinf
./build/cordon-one-rc5-train-think eval-dev full         runs/rc5_curves/<ckpt>.cinf
./build/cordon-one-rc5-train-think star-think <base.cinf> <out.cinf> <n_prompts> <steps> <lr> [B=6]
./build/cordon-one-rc5-train-think compress <core.cinf> <out_dir> <prefix> <mb1> <mb2>
```
