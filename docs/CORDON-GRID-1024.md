# Cordon-Grid-1024: Pure-`.cor` 1,024-Logical-Core, 8-Domain Sparse Engine

**Branch:** `inf/cordon-1024-domains` (isolated worktree from `inf/cordon-inf-engine` `9c82b05`)  
**Implementation:** 100% pure Cordon (`inf/inf_grid1024.cor`, `tests/grid1024_proofs.cor`) — zero handwritten C++, zero Python, zero external ML libraries.

> **Hardware Transparency:** These are **1,024 logical micro-expert cores across 8 explicit domains** running with sparse $O(k)$ top-$k$ conditional activation in bounded RAM on our physical CPU threads today via Cordon's native OpenMP `parallel for`. The architecture is explicitly partitioned so each domain or individual micro-expert core shards 1:1 onto up to 1,024 physical CPU cores or distributed cluster/VPS nodes.

---

## 1. Architecture Overview

### 8 Explicit Cognitive Domains × 128 Micro-Expert Cores = 1,024 Addressable Cores

| Domain ID | Domain Name | Global Core IDs | Role |
|---:|---|---|---|
| `0` | `MEMORY_BIND` | `0..127` | Key-value association, episodic binding, recall |
| `1` | `MATH_ARITH` | `128..255` | Arithmetic, algebraic & numeric transforms |
| `2` | `LOGIC_CAUSAL` | `256..383` | Boolean, causal & relational inference |
| `3` | `CORDON_CODE` | `384..511` | `.cor` code synthesis, AST & execution |
| `4` | `LANGUAGE` | `512..639` | Syntax, semantics, phrasing & discourse |
| `5` | `AKI_VERIFY` | `640..767` | Consistency checks, verification & error detection |
| `6` | `PLANNING` | `768..895` | Multi-step decomposition & horizon lookahead |
| `7` | `WORLD_SKILLS` | `896..1023` | General world knowledge & domain skills |

### Two-Stage Hierarchical Sparse Router
For each input vector $x \in \mathbb{R}^D$:
1. **Stage 1 — Domain Router ($D \to 8$):** computes $p_{\text{dom}} = \text{softmax}(W_{\text{dom}} x + b_{\text{dom}})$ and selects top-$K_{\text{dom}}$ domains with gate weights $g_{\text{dom}}[s] = p_{\text{dom}}[d_s]$.
2. **Stage 2 — Intra-Domain Core Router ($D \to 128$ per selected domain):** only evaluates the 128-core gate inside each selected domain $d_s$, selects top-$K_{\text{core}}$ micro-expert cores, and normalises their weights $\alpha_{\text{core}} = \text{softmax}(z_{\text{core}}[\text{top-}K_{\text{core}}])$.
3. **Micro-Expert Core (SwiGLU FFN, $D \to R \to D$):**
   $$\text{Core}_{d,c}(x) = W_2\big(\text{SiLU}(W_1 x) \odot (W_3 x)\big)$$
   $$y = x + \sum_{s=0}^{K_{\text{dom}}-1} g_{\text{dom}}[s] \sum_{r=0}^{K_{\text{core}}-1} \alpha_{\text{core}}[s, r] \cdot \text{Core}_{d_s, c_{s,r}}(x)$$
4. **Differentiable Switch Load-Balancing Loss:** applied to both Stage-1 domain probabilities ($L_{\text{bal,dom}} = N_D \sum_d f_d P_d$) and Stage-2 intra-domain core probabilities ($L_{\text{bal,core}}$).
5. **Sparse Analytical Backward + Lazy Sparse AdamW:** tracks touched domains and unique touched core IDs (`active_core_list`) so both gradient zeroing and AdamW updates touch only activated cores (with per-core lazy bias-correction counters `core_step[gid]`).
6. **`CG1K` Binary Checkpoint Format:** IEEE-754 `f32` weights with 32-byte header and trailing 64-bit FNV-1a integrity checksum verified on every load.

---

## 2. Parameter & Memory Accounting (Full `D=128, R=32, k_dom=1, k_core=2`)

| Metric | Value |
|---|---:|
| Total Logical Cores | **`1,024`** (`8` domains × `128` cores) |
| Active Cores per Token | **`2`** (**`0.195%`** of core FLOPs) |
| Total Addressable Parameters | **`12,716,040`** (`12.72M`) |
| Active Parameters per Token (Cores + Routers) | **`42,120`** (**`0.331%`** active) |
| Peak Process RAM (`VmHWM`, 4,096-token stream) | **`100.90 MB`** (1T) / **`101.82 MB`** (2T) — **`0.00 MB` growth** |
| `CG1K` Checkpoint Size on Disk | **`50,864,200` bytes** (`48.51 MB`) |
| Throughput (`OMP_NUM_THREADS=1`) | **`42,227 tok/s`** (`4,096` tokens in `97 ms`) |
| Throughput (`OMP_NUM_THREADS=2`) | **`78,769 tok/s`** uncontended (`52 ms`, `1.87×` scaling; `36,901–78,769 tok/s` under concurrent host load) |

---

## 3. Verified 5-Proof Native Suite (`tests/grid1024_proofs.cor`)

Build & run:
```bash
OMP_NUM_THREADS=2 ./build/cordon check inf/inf_grid1024.cor tests/grid1024_proofs.cor
OMP_NUM_THREADS=2 ./build/cordon build inf/inf_grid1024.cor tests/grid1024_proofs.cor -o /tmp/grid1024_proofs
OMP_NUM_THREADS=2 /tmp/grid1024_proofs
```

| Proof | Status | Verified Metrics |
|---|---|---|
| **Proof 1 — Analytical Gradcheck** | **PASS** | `max_rel_err = 4.60e-4` (`< 1e-3`): Stage-1 `4.60e-4`, Stage-2 `8.41e-5`, Cores `2.38e-4`, `dx` `4.87e-5` (task + Stage-1 & Stage-2 Switch aux losses enabled) |
| **Proof 2 — Sparse Compute & Flat RAM** | **PASS** | `12,716,040` total / `42,120` active params (`0.331%`), `0.195%` core FLOPs, flat `VmHWM = 100.90–101.82 MB`, `42,227 tok/s` (1T) / `78,769 tok/s` (2T), `0` NaN/Inf |
| **Proof 3 — All-1,024-Core Addressability** | **PASS** | **`8/8` active domains** (`dom_entropy = 0.9938`), **`994/1,024` unique cores utilised** (`97.1%`, `121–126/128` per domain, `core_entropy = 0.9466`), `aux_dom = 1.024`, `aux_core = 1.179` |
| **Proof 4 — Controlled Domain Specialisation** | **PASS** | Held-out MSE **`0.0937` vs `0.1758`** (**`-46.7%`** vs equal-FLOP dense, wins **8/8 domains**); Accuracy **`455/512 (88.9%)` vs `308/512 (60.2%)`** (**`+28.7%`**); Unsupervised Stage-1 **`72.1%` cluster purity** (`5.8×` random) & **`94.1%` per-domain routing consistency** |
| **Proof 5 — Bit-Exact `CG1K` Resume** | **PASS** | `50,864,200`-byte checkpoint, `max_weight_diff = 0.0`, `max_output_diff = 0.0`, 1-byte corruption rejected via 64-bit FNV-1a checksum |

---

## 4. Controlled Domain-Specialisation Breakdown (Proof 4)

- **Benchmark:** 8-domain non-linear symbolic/mathematical transformation task ($D=32$, 512 unseen held-out examples = 64 per domain).
- **Fairness:** Grid-1024 (`k_dom=2, k_core=2, R=8` → `4/1,024 = 0.391%` active cores, `3,072` active core FLOPs/token) vs Equal-Active-FLOP Dense SwiGLU (`R_dense=32`, exact same `3,072` active core FLOPs/token), trained on identical batches for 1,800 steps (`B=64, lr=0.005`). **Zero domain labels were given to the router.**

| True Domain | Grid-1024 Held-Out MSE | Equal-FLOP Dense MSE | Stage-1 Top-1 Routing Vector `[r0..r7]` |
|---|---:|---:|---|
| `0: MEMORY_BIND` | **`0.0782`** | `0.1731` | `[64, 0, 0, 0, 0, 0, 0, 0]` (100%) |
| `1: MATH_ARITH` | **`0.1429`** | `0.3089` | `[0, 0, 0, 0, 0, 64, 0, 0]` (100%) |
| `2: LOGIC_CAUSAL` | **`0.0403`** | `0.0909` | `[63, 1, 0, 0, 0, 0, 0, 0]` (98.4%) |
| `3: CORDON_CODE` | **`0.0604`** | `0.1302` | `[0, 0, 0, 0, 0, 0, 64, 0]` (100%) |
| `4: LANGUAGE` | **`0.0798`** | `0.0850` | `[0, 1, 0, 0, 6, 0, 57, 0]` (89.1%) |
| `5: AKI_VERIFY` | **`0.2139`** | `0.3600` | `[0, 0, 0, 64, 0, 0, 0, 0]` (100%) |
| `6: PLANNING` | **`0.0205`** | `0.1269` | `[0, 0, 42, 0, 0, 22, 0, 0]` (65.6%) |
| `7: WORLD_SKILLS` | **`0.1132`** | `0.1312` | `[0, 0, 0, 0, 0, 0, 0, 64]` (100%) |
| **Overall (512 unseen)** | **`0.0937` (-46.7%)** | `0.1758` | **Purity `72.1%` / Consistency `94.1%`** |

---

## 5. 1-to-1,024 Physical Core & Cluster Sharding Topology

Because the 1,024 micro-expert cores are stored as contiguous per-core weight blocks (`core_w1/w3/w2[gid * R * D ..]`) behind a two-stage hierarchical router, the exact same `.cor` engine maps cleanly to any hardware scale:

1. **Single Machine (1–64 CPU cores, today):** All 1,024 logical cores reside in `~50 MB` of host RAM (`D=128, R=32`); `parallel for` dispatches batch tokens & active cores across `OMP_NUM_THREADS`.
2. **8-Node Domain Cluster (1 node per domain):** Each node owns 1 Stage-2 router (`128 × D`) and 128 cores (`~6.3 MB` at `D=128, R=32`, or `~400 MB` at `D=1024, R=256`). A tiny replicated Stage-1 router (`8 × D`) dispatches each token to only `K_dom` domain nodes.
3. **1,024-Core Hardware / Multi-Node Fabric (1 physical core per micro-expert):** Each physical core holds exactly 1 micro-expert (`w1, w3, w2`). Token dispatch is a single point-to-point send of vector $x \in \mathbb{R}^D$ to the `K_dom × K_core` selected cores, followed by weighted reduction — zero all-to-all dense weight communication.
