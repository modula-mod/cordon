# Cordon-Inf-v1: Working Unbounded-Context Pure-`.cor` Model Report

**Date:** 2026-12-27 (UTC)  
**Branch:** `inf/cordon-inf-engine`  
**Implementation:** 100% pure Cordon (`.cor`) — `inf/inf_core.cor`, `inf/inf_memory.cor`, `inf/inf_ckpt.cor`, `inf/inf_data.cor`, `inf/inf_cli.cor` — compiled with self-hosted `build/cordon` (zero handwritten C++, zero Python, zero external ML libraries).

---

## 1. Frozen Checkpoint & Integrity

- **Checkpoint:** `/workspace/cordon-inf/runs/cordon_inf_v1_working.cinf` (`19 MB`, `chmod 444` read-only)
- **SHA-256:** `b796a08b84a7a066c839ad14ae2433c3c146a0e011e7137f9392c89993f80107`
- **Base Checkpoint:** `/workspace/cordon-inf/runs/cordon_inf_47m_books.cinf` (`c5579a7a4fb21382a05cbbbdc816a2aa0a0e22ea72aeb53308ee08de6b816269`)
- **Architecture:** `V = 768, L = 6, D = 256, H = 8 (HD = 32), MLP = 640, W = 128, S_max = UNBOUNDED` (`4,734,256` params, `884,768` B neural state, `492,800` B bounded episodic memory)
- **Fine-Tuning Run:** `3,000` steps (`batch = 8, T = 96` -> `2,304,000` tokens, `OMP_NUM_THREADS=8`, `405.3 ms/step`, `20.3 min` wall-clock, peak training `VmHWM = 999.7 MB`), cosine LR `0.0014 -> 0.0001`, 3-stream mixture: 25% carried-state English books, 37.5% keyed skills/relations/Cordon/chat, 37.5% untruncated CEL multi-step traces + `[MEM_REASON]` + in-context `FACT/QUERY`.
- **Verification Discipline:** Checkpoint was frozen read-only and SHA-256 hashed in `runs/SHA256SUMS.txt` **before** running any post-freeze sealed benchmark. All scoring strips prompts and evaluates only raw greedy continuations (`rep_pen = 1.0`).

---

## 2. Verified Scoreboard

### A. Language Modeling (`datasets/eval/heldout.txt` vs Trigram `4.0888`)

| Model (100% pure `.cor`) | Params | `S_max` | Held-out 32w | Unbroken 76,235-tok Stream | Delta vs Trigram |
|---|---:|---|---:|---:|---:|
| Trigram baseline | — | — | `4.0888` | — | `0.0000` |
| `cordon_inf_47m_books.cinf` (base) | 4.73M | UNBOUNDED | `3.9167` | `3.7825` | `-0.172` / `-0.306` |
| **`cordon_inf_v1_working.cinf` (v1)** | **4.73M** | **UNBOUNDED** | **`3.9011`** | **`3.6584`** | **`-0.188` / `-0.430`** |

Carrying state across all `76,235` unbroken tokens of `heldout.txt` improves loss by **`-0.2427` nats** over fresh 64-token windows (`3.9011 -> 3.6584`) and beats even the books-only base checkpoint (`3.7825`) by `-0.1241` nats.

### B. 100,000-Token Constant-RAM Streaming & NIAH

| Benchmark | Depth | `VmHWM` RAM | Throughput | Neural-only (`ep=0`) | Full Cordon-Inf (`ep=1`) | Non-finite |
|---|---:|---:|---:|---:|---:|---:|
| `stream-bench` | 1,000 tok | `97.41 MB` | `1,006.0 tok/s` | — | — | `0` |
| `stream-bench` | 16,384 tok | `97.41 MB` | `995.2 tok/s` | — | — | `0` |
| `stream-bench` | 65,536 tok | `97.41 MB` | `952.3 tok/s` | — | — | `0` |
| `stream-bench` | 100,000 tok | **`97.41 MB`** | **`937.5 tok/s`** | — | — | **`0`** |
| `niah-bench` | 1K -> 100K | **`97.33 MB`** | — | `0 / 8` (0%) | **`8 / 8` (100%)** | `0` |

### C. 100,000-Token Multi-Fact Retrieval + Unseen Compositional Reasoning (`100k-reason`)

20 unseen facts (10 pairs: 5 unseen 2-hop ownership chains + 5 unseen arithmetic/comparison pairs) planted at **10% (`10,000` tok)** and **60% (`60,000` tok)** depth inside a **100,000-token** `english-books.txt` stream (`964.1 tok/s`, `119.62 MB` peak RAM). `inf_memory.cor` retrieves raw stored facts only (zero arithmetic or chaining shortcuts) and passes `[MEM] k1 = v1; k2 = v2\n` to the pure neural model:

| Metric | Result |
|---|---:|
| **Raw facts retrieved by `inf_memory.cor`** (from 10K & 60K tok back) | **`20 / 20` (100%)** |
| **Complete 2-fact pairs retrieved accurately** | **`10 / 10` (100%)** |
| **End-to-end 100K-token neural compositional reasoning (exact)** | **`0 / 10` (0%)** — `0 / 5` chains, `0 / 5` arithmetic |

### D. Unseen Relational Linkage & Post-Freeze Sealed CEL Multi-Step Benchmark (`eval-v1`)

| Benchmark (Prompt-Stripped Exact Greedy) | Result |
|---|---:|
| Unseen Relational Linkage (`synth_test_relations.tsv`, 240 items) | `14 / 240` (5.8%) — `add 5/180`, `mul 9/60`, Andrei `50+150=200` `0 / 3` |
| Sealed CEL Multi-Step Total (36 items, disjoint operands/entities/constants) | `0 / 36` exact |
| Sealed `[CEL:math]` exact answer / full valid trace (12 items) | `0 / 12` / `0 / 12` |
| Sealed `[CEL:world]` exact answer / full valid trace (12 items) | `0 / 12` / `0 / 12` |
| Sealed `[CEL:code]` compiled & executed Cordon programs (12 items) | `0 / 12` |
| Native Unit Proofs (`tests/inf_proofs.cor`) | **`4 / 4` PASS** (RoPE @ `1,000,000`, step-vs-chunk `5.96e-8`, CINF exact resume `0.0`, episodic 100K bounded) |

---

## 3. Raw Unedited Live Outputs

### Working Greedy Skill Outputs (`eval-v1`, `rep_pen = 1.0`)
- **`[SKILL:chat] User: Hello! Who are you?\nAssistant: `**
  ```text
  I am doing well and ready to help. What are we working on today?
  ```
- **`[SKILL:cpp] Write a C++ function to compute the factorial of n.`**
  ```cpp
  int factorial(int n) {
      int res = 1;
      for (int i = 2; i <= n; ++i) res *= i;
      return res;
  }
  ```
- **`[SKILL:recipes] How do I make pasta aglio e olio?`**
  ```text
  Ingredients: 200g spaghetti, 4 cloves garlic, 3 tbsp olive oil, chili flakes, parsley, salt.
  Steps:
  1. Boil spaghetti in salted water...
  ```

### Multi-Turn Unbounded-Context `chat` Session (`runs/chat_demo_v1.txt`)
```text
CORDON_INF_CHAT ready ckpt=runs/cordon_inf_v1_working.cinf ep=1 S_max=UNBOUNDED
USER: Hello! Who are you?
CORDON: I am doing well and ready to help. What are we working on today?
[STORED] FACT: project_codename = Orion-7. (stream_pos=80 ep_count=1)
USER: Give me a quick dinner idea.
CORDON: Pasta aglio e olio or a cheese omelet with toast are both fast, simple, and take under fifteen minutes.
[STATS] stream_pos=225 state_norm=94.44512328443153 ep_count=3 VmHWM_MB=78.9453125
[SAVE] path=/tmp/chat_session_v1.cinf ok=1 stream_pos=225
[RESET] stream_pos=0 ep_count=0
[LOAD] path=/tmp/chat_session_v1.cinf ok=1 stream_pos=225 ep_count=3
```

### Raw Unedited Failure Samples (`100k-reason` & `eval-v1`)
- **`100k-reason` Item 0 (2-hop chain):** `mem=[[MEM] relic_loc = belfry; belfry_owner = Soren]` -> `expected=[Soren]`, `raw=[STEP: hat_loc -> kitchen -> Nora<NL>ANSWER: Nora]`
- **`100k-reason` Item 5 (arithmetic):** `mem=[[MEM] zenith = 37; nadir = 48]` -> `expected=[85]`, `raw=[STEP: 38 + 48 = 88<NL>ANSWER: 88]`
- **`100k-reason` Item 9 (arithmetic):** `mem=[[MEM] delta_p = 61; delta_q = 24]` -> `expected=[37]`, `raw=[STEP: 61 > 25 = 34<NL>ANSWER: 34]`
- **`[CEL:world]` Item 0:** `expected=[beacon = on]`, `raw=[STEP1: power_on -> power = on<NL>STEP2: turn_on door -> power = on<NL>ANSWER: valve = on]`
- **`[CEL:code]` Item 0 (`eval_add11`):** `fn=[fn calc_sum2(a: i64, b: i64) -> i64 {<NL>    return x - 15;<NL>}]`

---

## 4. Honest Failure Analysis & Root Causes for v2

The streaming architecture, constant-RAM execution (`97.4 MB` at 100K tokens, `~940–1,000 tok/s`), language modeling (`3.6584` unbroken 76K-token stream), and multi-fact retrieval (`20/20 = 100%` across 100K tokens) all worked cleanly. Neural compositional generalization on unseen entities/operands was the clear bottleneck (`14/240` relations, `0/36` CEL, `0/10` 100K-reason), with three clear root causes diagnosed from the raw outputs:

1. **Unshuffled category blocks in `inf_data.cor`:** `data_build_cel_and_mem_train()` emitted all 750 `[CEL:math]`, then 600 `[CEL:world]`, then 500 `[CEL:code]`, then 1,000 chains, then 1,800 arithmetic items contiguously, and `data_build_cordon_and_chat()` sat at the very end of `skills_txt` (~1.5% of tokens). Workers specialized on one contiguous block per epoch instead of seeing shuffled multitask batches (also causing `[SKILL:cordon]` to fall back to C++).
2. **Closed small entity pools prevented induction-head copying:** Using 16 fixed owner names (`Lira, Nora, Vera...`) and 8 fixed devices (`lamp, fan, door, valve...`) allowed the model to drive `cel_mem` loss to `0.12` by memorizing training tokens rather than copying novel prompt tokens (hence outputting `Nora` / `valve` on unseen `Soren` / `beacon`). Replacing closed pools with random synthetic identifiers per example forces true copy/induction attention.
3. **Train-vs-eval `stream_pos` distribution shift:** Fine-tuning carried `sts[w]` up to `stream_pos > 250,000` on independent skill/CEL examples without periodic state resets, whereas single-shot eval runs at `stream_pos = 0`. Mixing fresh-state (`pos = 0`) short examples with carried-state long streams fixes this directly.

---

## 5. CLI Usage & Reproduction

```bash
# Check & compile pure-.cor Cordon-Inf CLI
./build/cordon check inf/inf_core.cor inf/inf_memory.cor inf/inf_ckpt.cor inf/inf_data.cor inf/inf_cli.cor
./build/cordon build inf/inf_core.cor inf/inf_memory.cor inf/inf_ckpt.cor inf/inf_data.cor inf/inf_cli.cor -o /tmp/inf_cli

# Single-shot query
OMP_NUM_THREADS=4 /tmp/inf_cli ask --ckpt runs/cordon_inf_v1_working.cinf --prompt "[SKILL:cpp] Write a C++ function to compute the factorial of n.\n" --max-new 80

# Interactive unbounded-context streaming chat (/save, /load, /stats, /reset, /quit)
OMP_NUM_THREADS=4 /tmp/inf_cli chat --ckpt runs/cordon_inf_v1_working.cinf --ep 1 --rep-pen 1.15

# Full post-freeze verification suite & 100K-token multi-fact reasoning benchmark
OMP_NUM_THREADS=4 /tmp/inf_cli eval-v1 --ckpt runs/cordon_inf_v1_working.cinf
OMP_NUM_THREADS=4 /tmp/inf_cli 100k-reason --ckpt runs/cordon_inf_v1_working.cinf --tokens 100000
OMP_NUM_THREADS=4 /tmp/inf_cli stream-bench --ckpt runs/cordon_inf_v1_working.cinf --tokens 100000
OMP_NUM_THREADS=4 /tmp/inf_cli niah-bench --ckpt runs/cordon_inf_v1_working.cinf
```
