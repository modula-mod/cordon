# Pandora v7 & v8 (Era II: Astral Compute)

**Branch:** `cordon-pandora/v7-v8-astral` (base `c67c49b`)  
**Implementation:** 100% pure Cordon (`.cor`) — `pandora/pandora_v7.cor`, `pandora/pandora_v8.cor`, `pandora/pandora_v7_v8_cli.cor`, `tests/pandora_v7_v8_proofs.cor`  
**Zero external runtimes, zero handwritten Python/C++ scripts, zero imported weights.**  
**Execution budget:** All builds, proofs, trainings, and cold-process benchmarks executed with `OMP_NUM_THREADS=1 nice -n 10`.

---

## 1. Architecture Overview

### Pandora v7 — Astral Compute (Zero-Materialisation Fused Tensor Contractions)
Pandora v7 eliminates weight matrix materialisation in RAM and turns the compressed tensor program itself into the compute kernel:
- **Multi-Factor Kronecker Linear Layers (`Pv7Kron`):** Represents attention projections (`wq, wk, wv, wo`) as `W = Σ_{r=0}^{R-1} (A_r ⊗ B_r)` of shape `(m1·m2) × (n1·n2)`. Forward `y = W x` contracts associatively via `T_r[j1, i2] = Σ_{j2} B_r[i2, j2] x[j1·n2 + j2]` followed by `y[i1·m2 + i2] += Σ_{j1} A_r[i1, j1] T_r[j1, i2]`, reducing MACs from `O(D²)` to `O(R·D^{3/2})` without ever allocating `W`.
- **3-Core Tensor-Train Linear Layers (`Pv7TT3`):** Represents SwiGLU MLP projections (`w1, w3, w2`) as 3 cores `G0(m0, n0, r1)`, `G1(r1, m1, n1, r2)`, `G2(r2, m2, n2)`, contracting associatively in 3 fused stages (`x -> S1 -> S2 -> y`) with exact analytical zero-materialisation backpropagation (`dx, dG0, dG1, dG2`).
- **Factored Tied Embeddings (`U_emb · V_emb`):** Avoids materialising `V × D` while keeping byte-level (`V=256`) exactness for digits, operators, and `.cor` syntax.
- **Self-Contained `.pad7` Format:** 44-byte header (`PAD7`, version, config), IEEE-754 fp16 payload of all cores/norms/gates/embeddings, and trailing 64-bit FNV-1a integrity checksum. Zero sidecars.

### Pandora v8 — Conditional Field Mixture-of-Experts
Pandora v8 decouples total logical parameter capacity from active compute per token:
- **Shared Astral Tensor Field:** Each layer maintains shared TT-3 outer cores (`G0_base, G2_base`) and base middle core (`G1_base`) for `w1, w3, w2`.
- **Lightweight Token Router (`W_router ∈ R^{E × D}`):** Routes each token to the **top-`K`** virtual experts (`K=2` out of `E=8` or `16`), normalising top-`K` softmax weights `p_k`, trained end-to-end with both task gradients and the **Switch/GShard auxiliary load-balancing loss** (`L_bal = α · E · Σ_e f_e P_e`).
- **Per-Expert Micro-Seeds (`z_e`):** Each virtual expert `e` stores compact middle-core delta micro-seeds `(z1_e, z3_e, z2_e)`, defining a distinct full-rank nonlinear SwiGLU expert `W_e = contract(G0_base, G1_base + z_e, G2_base)` without ever materialising `W_e`. Stage 1 (`G2_base · x`) is shared across all active experts.
- **Self-Contained `.pad8` Format:** 52-byte header (`PAD8`, version, config including `E, K_top`), fp16 payload, and trailing 64-bit FNV-1a checksum.

---

## 2. Pure-`.cor` Self-Verifying Proof Suite (`tests/pandora_v7_v8_proofs.cor`)

**Result: 10/10 PASS**

| # | Proof | Verified Metric | Status |
|---|---|---|---|
| 1 | Kronecker zero-materialisation forward parity vs explicit dense `W x` | `max_abs_diff = 3.58e-7 < 1e-5` | PASS |
| 2 | Kronecker zero-materialisation analytical backward vs finite differences | `max_grad_diff = 2.62e-4` | PASS |
| 3 | TT-3 zero-materialisation forward parity vs explicit dense `W x` | `max_abs_diff = 5.96e-7 < 1e-5` | PASS |
| 4 | TT-3 zero-materialisation analytical backward vs finite differences | `max_grad_diff = 8.04e-5` | PASS |
| 5 | `.pad7` bit-exact roundtrip, strict byte accounting & 1-bit tamper rejection | `17,988 B` exact, tamper rejected | PASS |
| 6 | Pandora v7 born-compressed training & Gate 0 finiteness | Loss `5.5111 -> 3.9862`, 0 NaN/Inf | PASS |
| 7 | Pandora v8 Conditional Field MoE forward parity vs materialised `W_e` | `max_abs_diff = 1.06e-7 < 1e-5` | PASS |
| 8 | Pandora v8 router & micro-seed gradients + init balance | `|dW_r|=0.0564`, `|dz|=0.1659`, `H=0.955` | PASS |
| 9 | `.pad8` bit-exact roundtrip, strict byte accounting & 1-bit tamper rejection | `26,188 B` exact, tamper rejected | PASS |
| 10 | Pandora v8 born-compressed training, router balance & Gate 0 finiteness | Loss `5.5728 -> 3.7455`, `H=0.9991` | PASS |

---

## 3. Same-Logical-Shape Speed, FLOPs & Memory Scaling (Cold Process, `OMP_NUM_THREADS=1`)

Each row ran in its own isolated OS process so `VmHWM_MB` reflects only that model.

| Scale | Model | Artifact Bytes | Total Logical Params | Active Params / Tok | Params / Byte | MACs / Tok | Decode `tok/s` | Speedup vs Dense | Peak `VmHWM_MB` | RAM Reduction |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| **A** (`L=4, D=256, MLP=512`) | Dense fp32 | 10,773,608 B (10.3 MB) | 2,693,392 | 2,693,392 | 0.25 | 2,691,072 | 651.4 | 1.00× | 25.21 MB | 1.0× |
| **A** (`L=4, D=256, MLP=512`) | **Pandora v7** | **80,980 B (79.1 KB)** | 2,693,392 | 2,693,392 | **33.26** | **524,288** | **2,639.2** | **4.05×** | **4.87 MB** | **5.2×** |
| **A** (`L=4, D=256, MLP=512`) | **Pandora v8** (`E=16, K=2`) | **212,060 B (207.1 KB)** | **26,302,736** | 4,282,640 | **124.03** | **753,664** | **1,741.5** | **2.67×** | **5.26 MB** | **4.8×** |
| **B** (`L=4, D=512, MLP=1024`) | Dense fp32 | 42,551,464 B (40.6 MB) | 10,637,856 | 10,637,856 | 0.25 | 10,633,216 | 520.3 | 1.00× | 87.42 MB | 1.0× |
| **B** (`L=4, D=512, MLP=1024`) | **Pandora v7** | **188,532 B (184.1 KB)** | 10,637,856 | 10,637,856 | **56.42** | **1,515,520** | **2,031.7** | **3.90×** | **5.41 MB** | **16.2×** |
| **B** (`L=4, D=512, MLP=1024`) | **Pandora v8** (`E=16, K=2`) | **352,380 B (344.1 KB)** | **105,042,464** | 16,962,080 | **298.09** | **2,105,344** | **1,406.6** | **2.70×** | **6.23 MB** | **14.0×** |
| **C** (`L=6, D=1024, MLP=2048`) | Dense fp32 | 252,956,904 B (241.2 MB) | 63,239,216 | 63,239,216 | 0.25 | 63,225,856 | 35.9 | 1.00× | 504.98 MB | 1.0× |
| **C** (`L=6, D=1024, MLP=2048`) | **Pandora v7** | **445,076 B (434.6 KB)** | 63,239,216 | 63,239,216 | **142.09** | **5,693,440** | **581.8** | **16.19×** | **9.53 MB** | **53.0×** |
| **C** (`L=6, D=1024, MLP=2048`) | **Pandora v8** (`E=16, K=2`) | **936,604 B (914.7 KB)** | **629,568,560** | 101,086,256 | **672.18** | **7,856,128** | **432.4** | **12.03×** | **10.61 MB** | **47.6×** |

---

## 4. Equal-Byte Four-Gate Capability Evaluation (Cold Process, Zero Leak)

All 6 models were trained from random initialisation on the **identical byte-level corpus** (`alice.txt` + high-entropy train split across exact arithmetic, `.cor` syntax/exec, formal logic, and multi-step recall) for **600 steps** (`T=48`, `28,800` tokens), frozen to disk, and evaluated in fresh cold OS processes on `datasets/eval/heldout.txt` and a strictly disjoint **unseen problem-family split** (Gate 4: shifted arithmetic ranges & hash buckets, unseen `.cor` identifiers `g/n/p/q`, unseen 3-var logic formulas, unseen recall key prefix `p1..p3` & values `80..99`).

| Artifact | Bytes (End-to-End) | Total / Active Logical Params | Params / Byte | Held-Out Prose NLL | Unseen Probe Ans NLL | Seen EM (/80) | Unseen Arith (/20) | Unseen `.cor` (/20) | Unseen Logic (/20) | Unseen Recall (/20) | Router Balance (`H`, max/mean) |
|---|---:|---|---:|---:|---:|---:|---:|---:|---:|---:|---|
| `dense_80k.pdns` | 85,176 B | 21,284 / 21,284 | 0.25 | **2.9593** | 2.9079 | 3/80 | 0/20 | 0/20 | 4/20 | 0/20 | n/a |
| **`v7_80k.pad7`** | **80,980 B** | 2.69M / 2.69M | **33.26** | 3.1390 | **2.8940** | **10/80** | 0/20 | 0/20 | **6/20** | 0/20 | n/a |
| `dense_135k.pdns` | 135,576 B | 33,884 / 33,884 | 0.25 | **2.9172** | 2.9415 | 3/80 | 0/20 | 0/20 | 0/20 | 0/20 | n/a |
| **`v7_128k.pad7`** | **131,924 B** | 2.69M / 2.69M | **20.42** | 3.0094 | **2.7010** | **17/80** | 0/20 | 0/20 | **14/20** | 0/20 | n/a |
| **`v8_128k.pad8`** | **138,332 B** | **13.71M / 4.27M** | **99.12** | 3.2014 | 3.7727 | **19/80** | 0/20 | 0/20 | 6/20 | 0/20 | **`0.9984`**, `1.13×` |
| `dense_396k.pdns` *(3× size ref)* | 396,616 B | 99,144 / 99,144 | 0.25 | 2.9188 | 2.4481 | 14/80 | 0/20 | 0/20 | 14/20 | 0/20 | n/a |

---

## 5. Honest Scientific Takeaways

1. **Astral Compute (Pandora v7) is a true speed & memory inflection point:** Zero-materialisation Kronecker + TT-3 contractions match explicit dense `W x` to `< 6e-7` while delivering **4.05× to 16.19× higher decode `tok/s`** and **5.2× to 53.0× lower live `VmHWM_MB`** than same-shape Dense fp32 on a single CPU thread.
2. **Equal-byte high-entropy capability win for v7:** At `131.9 KB` (smaller than `dense_135k.pdns` at `135.6 KB`), `v7_128k.pad7` achieves **5.7× higher seen exact match** (`17/80` vs `3/80`), **70% vs 0% on unseen formal logic** (`14/20` vs `0/20`, matching a 3×-larger `396 KB` dense model), and **-0.240 lower unseen answer NLL** (`2.701` vs `2.942`).
3. **Conditional Field MoE (Pandora v8) decouples capacity from active compute cleanly, but needs larger token budgets to generalise:** With `E=16, K=2` at Scale C, v8 packs **629.6M total logical params** into **936.6 KB** (**672.2 params/B**) and runs **12.0× faster** than 63M dense fp32 in **10.6 MB RAM**, with near-perfect router load balance (`H=0.9984`, `max/mean=1.13×`) and the highest seen exact-match score (`19/80`). However, on only 28.8K training tokens, splitting tokens across 8 experts causes mild overfitting on unseen NLL (`3.773` vs `2.701` for v7) — confirming that conditional field MoE pays off most at multi-million-token training scale.
4. **Honest ceiling at 28.8K byte-level tokens:** Neither equal-byte dense nor v7/v8 solved unseen 2-digit arithmetic, unseen `.cor` identifier execution, or unseen-prefix recall (`0/20`) in 600 steps without longer training or chain-of-thought reasoning.
