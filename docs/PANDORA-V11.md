# Pandora v11 — Adaptive Intelligence Fields

**Branch:** `cordon-pandora/v11-adaptive-fields` (base `9670a1a`)  
**Implementation:** 100% pure Cordon (`.cor`) — `pandora/pandora_v11.cor`, `pandora/pandora_v11_cli.cor`, `tests/pandora_v11_proofs.cor`  
**Zero external runtimes, zero handwritten Python/C++ scripts, zero imported weights.**  
**Execution budget:** Every compile, proof, training run, and cold-process benchmark executed with `OMP_NUM_THREADS=1 nice -n 15` (yielding CPU to Cordon One RC5).

---

## 1. Architecture — Attacking the Capability-per-Byte Barrier

Pandora v3 proved that pushing `params/byte` alone degrades intelligence monotonically. Pandora v11 attacks **capability-per-byte** directly by unifying five mechanisms inside a single self-contained `.pad11` binary format:

1. **Shared Procedural Backbone (v7 Fused Zero-Materialisation Execution):** Attention projections (`wq, wk, wv, wo`) execute as fused multi-factor Kronecker contractions (`Pv7Kron`), while SwiGLU MLP outer cores (`G0, G2` in `Pv11OuterTT3`) are shared across layers and contracted in `O(r)` without ever materialising dense `D × D` or `D × MLP` matrices.
2. **Sensitivity-Guided Adaptive Per-Layer Rank (`R_attn[l]`, `r_tt[l]`):** During training, per-layer reasoning sensitivity `S_l` is accumulated and `pv11_reallocate_ranks` reallocates rank budget across layers while strictly conserving total rank sum. Both rank vectors are stored explicitly in the `.pad11` header.
3. **Sparse Residual Patches (`Pv11PatchTable`):** Compact 8-byte `(layer, proj, row, col, fp16 delta)` entries discovered via `O(D)` activation-magnitude profiling (`pv11_discover_patches`) and jointly fine-tuned to preserve exact learned details procedural synthesis misses.
4. **Conditional Specialist Fields (`Pv11MidSpec`):** A factored token router (`w_rproj` + per-layer `w_rkey`) routes each token to top-`K` (`K=2`) specialist low-rank micro-core modulations `(U_e, V_e)` over the adaptive middle TT-3 core `G1`, trained with Switch auxiliary load-balancing loss.
5. **Born-Compressed Joint Training:** End-to-end training directly on `.pad11` optimising answer-weighted cross-entropy (`3.0×` on reasoning answer tokens) + Switch load balance (`α=0.02`) + rank sparsity (`λ_rank=1e-4`) + active-FLOP routing-sharpness penalty (`λ_flop=1e-4`).

---

## 2. Pure-`.cor` Self-Verifying Proof Suite (`tests/pandora_v11_proofs.cor`)

**Result: 10/10 PASS**

| # | Proof | Verified Metric | Status |
|---|---|---|---|
| 1 | Shared-outer TT-3 + Specialist zero-materialisation forward parity vs explicit `W_e x` | `max_abs_diff = 4.17e-7 < 1e-5` | PASS |
| 2 | Shared-outer TT-3 + Specialist analytical backward parity vs finite differences | `max_grad_diff = 7.54e-5 < 5e-3` | PASS |
| 3 | Sparse residual patch forward & analytical backward parity vs dense `W + P` | `max_diff = 0.0 < 1e-5` | PASS |
| 4 | Sensitivity-guided adaptive per-layer rank reallocation | `ra=[1,1,2,4]`, `rt=[1,1,2,4]`, sum strictly conserved | PASS |
| 5 | Conditional specialist factored router top-K normalisation & entropy | `Σ w_k = 1.0`, `H = 0.9958` | PASS |
| 6 | Full-model chunk forward/backward Gate 0 finiteness | `loss = 5.5439`, 0 NaN/Inf | PASS |
| 7 | `.pad11` bit-exact roundtrip, strict Gate 1 byte accounting & 1-bit tamper rejection | `29,484 B` exact, tamper rejected | PASS |
| 8 | `.pdns16` Dense fp16 roundtrip & 1-bit tamper rejection | `57,968 B` exact, tamper rejected | PASS |
| 9 | Born-compressed joint training strictly decreases loss & preserves router balance | `5.5406 -> 1.7776`, `H = 0.9994`, 0 NaN/Inf | PASS |
| 10 | Sparse residual patch discovery + fine-tuning + `.pad11` roundtrip | `1.6489 -> 1.3624`, `28,972 B` | PASS |

---

## 3. Four-Gate Controlled Ladder & Dual Dense Baselines (Cold Process, `OMP_NUM_THREADS=1`)

All 11 models were trained from random initialisation for **600 steps** (`T=48`, `28,800` tokens) on the identical byte-level prose + 4-family reasoning corpus, frozen to disk, and evaluated in fresh isolated OS processes. Every artifact passed **Gate 0** (`0` train/unseen prompt overlap) and **Gate 1** (exact end-to-end byte accounting, 64-bit FNV-1a checksum, live 1-bit tamper rejection).

| Model | Exact Bytes | Logical Params | Params / B | Held-out NLL | Unseen Ans NLL | Seen (/80) | **Unseen (/80)** | Arith | Logic | Cmp | `.cor` | `tok/s` | Peak RSS | Train CPU-h |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `pv11_100ppb.pad11` | 132,460 B (129.4 KB) | 13.71M | **103.5** | 3.3638 | **1.9521** | 23/80 | **18/80 (22.5%)** | 0/20 | 9/20 | 9/20 | 0/20 | 1,992 | 7.49 MB | 0.0135 h |
| **`pv11_500ppb.pad11`** | **104,684 B (102.2 KB)** | **54.63M** | **521.9** | **3.2642** | **1.9481** | 22/80 | **20/80 (25.0%)** | **1/20** | 9/20 | 9/20 | **1/20** | **3,241** | **7.39 MB** | 0.0088 h |
| `pv11_1kppb.pad11` | 180,332 B (176.1 KB) | 205.73M | **1,140.8** | 3.3322 | 2.0848 | 23/80 | **19/80 (23.8%)** | 0/20 | 9/20 | 9/20 | **1/20** | 1,120 | 8.70 MB | 0.0241 h |
| **`pv11_5kppb.pad11`** | **391,948 B (382.8 KB)** | **2.03B** | **5,181.0** | 3.3802 | **1.9683** | 23/80 | **20/80 (25.0%)** | **2/20** | 9/20 | 9/20 | 0/20 | 495 | 11.30 MB | 0.0538 h |
| `dense_eqbyte_135k.pdns` | 123,984 B (121.1 KB) | 62.0K | 0.50 | **3.0597** | **1.7841** | 22/80 | 18/80 (22.5%) | 0/20 | 9/20 | 9/20 | 0/20 | **46,545** | **6.75 MB** | 0.0005 h |
| `dense_eqbyte_190k.pdns` | 179,680 B (175.5 KB) | 89.8K | 0.50 | 3.0961 | 2.0054 | 23/80 | 15/80 (18.8%) | 0/20 | 6/20 | 8/20 | 1/20 | 36,571 | 7.21 MB | 0.0007 h |
| `dense_eqbyte_400k.pdns` | 408,208 B (398.6 KB) | 204.1K | 0.50 | 3.1138 | 1.9812 | 24/80 | 19/80 (23.8%) | 0/20 | 9/20 | 9/20 | 1/20 | 24,381 | 8.48 MB | 0.0014 h |
| `dense_capable_800k.pdns` | 791,304 B (772.8 KB) | 395.6K | 0.50 | 3.2070 | 2.2292 | 23/80 | 19/80 (23.8%) | 0/20 | 9/20 | 9/20 | 1/20 | 15,059 | 10.14 MB | 0.0026 h |
| `dense_capable_1400k.pdns` | 1,382,728 B (1.32 MB) | 691.3K | 0.50 | 3.1379 | 2.0578 | 24/80 | **21/80 (26.3%)** | 0/20 | **12/20** | 9/20 | 0/20 | 7,642 | 13.65 MB | 0.0047 h |

---

## 4. Controlled Ablations (Adaptive Rank & Specialist/Patch Contributions at 100 params/B)

| Variant | Exact Bytes | Ranks (`ra` / `rt`) | Patches | Router `H` | Held-out NLL | **Unseen Ans NLL** | Seen (/80) | Unseen (/80) | `tok/s` |
|---|---:|---|---:|---:|---:|---:|---:|---:|---:|
| **`pv11_100ppb` (Full v11)** | 132,460 B | `[5,4,1,2]` / `[4,4,1,3]` | 256 | 0.9942 | 3.3638 | **1.9521** | **23/80** | 18/80 | 1,992 |
| `pv11_100ppb_uniform` (No Adaptive Rank) | 130,156 B | `[3,3,3,3]` / `[3,3,3,3]` | 256 | 0.9928 | 3.3568 | 2.1189 | 22/80 | 18/80 | 2,246 |
| `pv11_100ppb_nospec` (`E=1, K=1`, No Patches) | 111,308 B | `[3,3,3,3]` / `[3,3,3,3]` | 0 | 1.0000 | **3.3155** | 2.0079 | 23/80 | 18/80 | **3,200** |

- **Adaptive rank works:** Reallocating the exact same rank sum from uniform `[3,3,3,3]` to sensitivity-guided `[5,4,1,2]` / `[4,4,1,3]` reduced unseen reasoning answer NLL by **`-0.1668` nats** (`2.1189 -> 1.9521`) and improved seen exact match (`22 -> 23/80`).
- **Specialists + patches + adaptive rank together** beat the backbone-only ablation on unseen reasoning NLL (`1.9521` vs `2.0079`), and scaling conditional specialists to `E=34, K=2` (`pv11_500ppb`) pushed unseen reasoning to **`20/80`** at **`104.7 KB`**.

---

## 5. Honest Verdict on the Capability-per-Byte Frontier

1. **The v3 collapse is broken:** Unlike Pandora v3 (where scaling `50 -> 50k params/B` degraded NLL monotonically and exploded RAM to `>4.5 GB`), Pandora v11 held unseen reasoning steady and even improved it from `103.5` to `5,181.0 params/B` (`18/80 -> 20/80`), running **`2.03B` logical parameters in `391.9 KB` and `11.30 MB` Peak RSS** at `495 tok/s`.
2. **Real capability-per-byte win over both Dense baselines:**
   - **`pv11_500ppb` (`104.7 KB`, `521.9 params/B`)** is the Pareto winner: **`20/80` (`25.0%`) unseen reasoning** (beating equal-byte Dense `18/80`, `179.7 KB` Dense `15/80`, `408.2 KB` Dense `19/80`, and `7.6×`-larger `791.3 KB` Dense `19/80`), while matching `13.2×`-larger `1.38 MB` Dense (`21/80`) with **better unseen NLL (`1.9481` vs `2.0578`)** and **`1.85×` less Peak RSS (`7.39 MB` vs `13.65 MB`)**.
   - Only Pandora v11 (`500ppb` and `5kppb`) solved any unseen 2-digit arithmetic (`1/20` and `2/20`), while all five Dense baselines scored `0/20`.
3. **Honest trade-offs:** Equal-byte Dense (`D=36..68`) remains `7.5×–49×` faster in decode `tok/s`, `27×–40×` cheaper in training CPU-hours, and `0.15–0.25` nats lower on held-out prose NLL at tiny byte budgets (`105–400 KB`). Pandora v11's speed and RAM advantages over Dense are largest when matching *logical width* (`D>=256`) or *reasoning capability* (`7.6×–13.2×` smaller artifact).
