# Pandora v2 — Sub-1-Bit Vector Quantisation, LUT Compressed-Domain Inference & VQ-STE Training

**Branch:** `cordon-pandora/v2-sub1bit` (branched from RC4 `7650522`)  
**Implementation:** 100% pure `.cor` (`pandora/pandora_v2.cor`, `pandora/pandora_v2_cli.cor`, `tests/pandora_v2_proofs.cor`)  
**Frozen baseline:** Cordon One RC4 core (`V=768, L=6, D=256, H=8, MLP=640, W=128`, `4,734,256` params, `18,941,172 B` raw fp32 `.cinf`, held-out NLL `3.4589`, live Peak RSS `95.19 MB`)

---

## 1. Why Pandora v1 Hit a Wall & What Pandora v2 Changes

Pandora v1 (`pandora/pandora_adaptive.cor`) used per-matrix SVD + scalar quantisation (`7.08 bpp / 4.52x` at 4 MB, `3.53 bpp / 9.06x` at 2 MB) and still unpacked weights back into dense fp32 `InfModel` tensors in RAM (`79.2 MB` Peak RSS).

Pandora v2 removes all three ceilings in pure `.cor`:

1. **Sub-1-Bit Shared-Codebook Vector Quantisation (VQ) + Canonical Huffman Entropy Coding (`.pad2`):**
   - Groups all 43 large matrices (`4,718,592` params, 99.67% of the model) into **4 cross-layer shared codebook groups**:
     - Group 0: `wte` (tied token embedding + LM head)
     - Group 1: Attention projections `wq, wk, wv, wo` across all 6 layers
     - Group 2: SwiGLU FFN `w1, w3` across all 6 layers
     - Group 3: SwiGLU FFN `w2` across all 6 layers
   - Every matrix `W[K, N]` is stored transposed as `[rows=N, cols=K]` with contiguous vector blocks of length `k` along the reduction dimension `K` and per-output-channel RMS scales (`fp16` for 2.0/1.0 bpp; `u8` + matrix `fp32` max for 0.5 bpp).
   - Codebooks are trained via subsampled **k-means++** seeding + **parallel Lloyd iterations** + **closed-form optimal per-channel scale refinement** (`scale[j] = dot(w_j, q_j) / dot(q_j, q_j)`).
   - Group index streams are losslessly compressed with **Canonical Huffman coding** (`max_bits <= 15`, automatic fallback to fixed-width packing if Huffman does not save bytes).
   - Self-verifying `.pad2` binary format: `"PAD2"` magic, version `2`, compact `u16` BPE merges, `fp16` norms/biases/codebooks, `int8+fp16` delta-rule gates, and trailing **64-bit FNV-1a integrity checksum** verified on every load.

2. **True On-the-Fly LUT Compressed-Domain Inference (Zero Dense fp32 Expansion in RAM):**
   - `pv2_load_pad2` loads directly into `PandoraV2Model` (`Array<u8>` indices + tiny `fp32` codebooks & scales — **~0.45–1.3 MB** total weight memory in RAM, never allocating `InfModel` or `InfBuf`).
   - `pv2_gemv_lut` precomputes `LUT[b, c] = dot(x_block[b], centroid[c])` once per block and accumulates each output channel via pure table lookups and additions (`y[j] = scale[j] * sum_b LUT[b, idx[j, b]]`).
   - Shared-input projections (`wq/wk/wv` on Group 1 and `w1/w3` on Group 2) reuse a single LUT per token step, cutting FLOPs below dense fp32 GEMV!

3. **Compression-Aware Training (VQ-STE + Direct Centroid/Scale PV-Tuning):**
   - `pv2_train_ste` trains directly through the quantised forward pass on clean data (`/workspace/cordon-dataset-01/runs/cds/library.cds` + `datasets/prepared/english-books.txt`, strictly excluding `heldout.txt`, Lantern, Cedar/Maple, and Stress Point v1/v2).
   - Hybrid loss `0.5 * CE + 0.5 * KL(RC4_raw || student)` updates shared codebooks and per-channel scales via exact analytical gradients (Adam) while updating fp32 shadow weights via Straight-Through Estimator (STE) with periodic index re-assignment, followed by continuous centroid/scale PV-Tuning polish.

---

## 2. Apples-to-Apples Benchmark Table on Frozen RC4 Core

All runs measured on `datasets/eval/heldout.txt` (`4,734,256` params, `OMP_NUM_THREADS=4`). Compression ratio is measured against frozen RC4 raw `.cinf` (`18,941,172 B`). Live Peak RSS is measured via Linux `/proc/self/status` `VmHWM` in standalone profiler processes.

| Variant | Method | Stored Bytes | Params/Byte | Bits/Param | Ratio vs RC4 Raw | Held-out NLL (full) | Top-1 Agree (2K) | Prefill tok/s | Decode tok/s | Live Peak RSS (VmHWM) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| RC4 raw (`4.73M`) | Dense fp32 `.cinf` | `18,941,172 B` (18.94 MB) | 0.250 | 32.01 | 1.00x | **3.4589** | 100.00% | 1,020 | 1,004 | 95.19 MB |
| RC4 Pandora v1 `4 MB` | SVD + scalar quant (unpacks fp32) | `4,187,788 B` (4.19 MB) | 1.130 | 7.08 | 4.52x | 3.4596 | 94.38% | 921 | 898 | 79.16 MB |
| RC4 Pandora v1 `2 MB` | ALS-SVD + scalar quant (unpacks fp32) | `2,090,940 B` (2.09 MB) | 2.264 | 3.53 | 9.06x | 3.5891 | 65.19% | 1,049 | 1,028 | 79.24 MB |
| **Pandora v2 `2.08 bpp` (post-hoc)** | Shared VQ (`k=4, C=256`) + Huffman + LUT | `1,229,030 B` (1.23 MB) | 3.852 | 2.08 | 15.41x | 3.8544 | 47.22% | 643 | 634 | **11.96 MB** |
| **Pandora v2 `2.08 bpp` (STE/PV)** | + 300-step PV-Tuning | `1,229,030 B` (1.23 MB) | 3.852 | 2.08 | 15.41x | **3.7083** | **54.35%** | 645 | 638 | **12.01 MB** |
| **Pandora v2 `0.98 bpp` (post-hoc)** | Shared VQ (`k=8, C=128`) + Huffman + LUT | `577,647 B` (578 KB) | 8.196 | 0.98 | 32.79x | 6.0155 | 2.54% | 1,438 | 1,430 | **10.80 MB** |
| **Pandora v2 `0.94 bpp` (VQ-STE)** | + 400 VQ-STE + 400 PV-Tuning | **`554,325 B`** (554 KB) | **8.541** | **0.94** | **34.17x** | **4.9323** | **16.65%** | 1,391 | **1,399** | **10.82 MB** |
| **Pandora v2 `0.50 bpp` (post-hoc)** | Shared VQ (`k=16, C=96`) + Huffman + LUT | `295,018 B` (295 KB) | 16.047 | 0.50 | 64.20x | 6.3886 | 0.49% | 2,000 | 1,954 | **10.55 MB** |
| **Pandora v2 `0.50 bpp` (VQ-STE)** | + 400 VQ-STE + 400 PV-Tuning | **`293,021 B`** (293 KB) | **16.157** | **0.50** | **64.64x** | **5.4337** | **7.76%** | 1,954 | **1,896** | **10.42 MB** |

---

## 3. Proofs & Integrity Verification

- **Compiler fixpoint:** `build/cordon-stage2.cpp == build/cordon-stage3.cpp` (`314,796 B`) — **PASS**
- **`tests/pandora_v2_proofs.cor` (6/6 PASS):**
  1. IEEE-754 fp16 round-trip precision — PASS
  2. Canonical Huffman lossless round-trip (skewed `1,924 B < 6,000 B` fixed, single-symbol, 256-symbol) — PASS
  3. Shared-codebook VQ + `.pad2` save/load round-trip — PASS
  4. On-the-fly LUT compressed-domain inference numerical equivalence vs unpacked dense `InfModel`: **`max_abs_diff = 2.14e-7 < 1e-4`** — PASS
  5. `.pad2` 64-bit FNV-1a checksum rejects 1-bit tamper — PASS
  6. VQ-STE compression-aware training strictly decreases loss (`4.1540 -> 3.9305`) — PASS
- **Existing proof suites:** `pandora_adaptive_proofs.cor` (7/7), `inf_proofs.cor` (all), `cordon_one_proofs.cor` (all), `cds_proofs.cor` (7/7) — **ALL PASS**
- **Checksums:** Recorded in `runs/SHA256SUMS_PANDORA_V2.txt`.
- **Immutability:** Frozen RC1–RC4 checkpoints and sealed Stress Point v1/v2 untouched.

---

## 4. Honest Assessment

**Where Pandora v2 shines:**
- **Eliminated dense fp32 weight expansion in RAM:** Live Peak RSS dropped **8.0x–9.1x** vs RC4 raw (`95.19 MB -> 10.42–12.01 MB`) and **6.6x–7.6x** vs Pandora v1 (`79.2 MB -> 10.42–12.01 MB`), proving true compressed-domain execution.
- **Faster than dense fp32 at sub-1-bit:** Because LUT dot-product reuse reduces multiply-adds as `k` grows, `0.94 bpp` (`34.2x`) decodes at **`1,399 tok/s`** (**1.4x faster** than raw fp32) and `0.50 bpp` (`64.6x`) decodes at **`1,896 tok/s`** (**1.9x faster** than raw fp32).
- **Strong 2.08 bpp (`15.4x`) bridge:** Reaches `3.7083` NLL and `54.35%` top-1 agreement in `1.23 MB` (nearly half the size of Pandora v1's `2.09 MB` and `6.6x` lower Peak RSS).
- **Compression-aware VQ-STE + PV-Tuning is essential below 1 bpp:** On `0.94 bpp` (`34.2x`), training cut NLL by **`-1.083`** (`6.0155 -> 4.9323`), lifted top-1 agreement **6.6x** (`2.54% -> 16.65%`), AND shrank the Huffman-coded file by `23 KB` (`578 KB -> 554 KB`). On `0.50 bpp` (`64.6x`), training cut NLL by **`-0.955`** (`6.3886 -> 5.4337`) and lifted top-1 agreement **15.9x** (`0.49% -> 7.76%`).

**What still limits extreme sub-1-bit compression on RC4:**
- **Tiny-model information bottleneck:** A `4.73M`-parameter model has very little over-parameterisation to spare. At `0.50 bpp`, the entire model is forced into `293 KB` — smaller than a single uncompressed PNG — so even after 800 STE/PV-Tuning steps, NLL is `5.43` (and `4.93` at `0.94 bpp`), far above the `3.46` raw baseline.
- **How to close the remaining gap:** (1) Apply Pandora v2 to a **larger, more redundant model** (e.g., RC5 once scaled up), where sub-1-bit VQ loses far less NLL per bit; (2) train **native born-compressed from step 1** on millions of tokens rather than 800 post-hoc fine-tuning steps; and (3) add **Hessian/activation-weighted k-means** + **mixed-precision allocation** (keeping sensitive `wte` at `2 bpp` while pushing deep FFN layers to `0.4–0.5 bpp`).
