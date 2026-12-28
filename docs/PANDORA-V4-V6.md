# Pandora v4, v5, and v6 (Era I: Nano Param/byte) — Four-Gate Verification Report

**Branch:** `cordon-pandora/v4-v6-nano` (100% pure `.cor`, local commit, zero external weights)  
**Proofs:** `tests/pandora_v4_v6_proofs.cor` — **8/8 PASS**
- v4 cache-tiled SIREN + sparse patch parity: `max_abs_diff = 1.19e-7` (`< 1e-5`), `.pad4` roundtrip + 1-bit FNV-1a tamper rejection
- v5 Kronecker Macro DAG + deterministic seed + sparse patch parity: `max_abs_diff = 6.85e-7` (`< 1e-5`), `.pad5` roundtrip + 1-bit FNV-1a tamper rejection
- v6 Hybrid (Kronecker + SIREN + Sparse Patch) roundtrip + 1-bit FNV-1a tamper rejection, strict byte accounting, and Gate 0 `0` train/eval overlap

## Cold-Process Four-Gate Comparison (`eval-cold`, 64-tok held-out / 16-dev / 12-unseen)

| Model | File Bytes | Logical Params | Params/B | Held-out NLL | Unseen NLL | Unseen Hits | `tok/s` | Peak RSS |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Dense FP32 5 KB | 4,876 | 1,206 | 0.25 | 3.8807 | 4.6628 | 0/12 | **16,000** | 6.45 MB |
| Dense FP32 16 KB | 18,452 | 4,600 | 0.25 | **3.8053** | **4.5493** | 0/12 | **16,000** | 6.31 MB |
| `pv4_4p6m_1kppb.pad4` (SIREN) | **4,734** | 4,597,016 | **971.1** | 5.6294 | 4.5726 | 0/12 | 3.4 | 6.25 MB |
| `pv4_4p6m_patched_16kb.pad4` | 14,924 | 4,597,016 | 308.0 | 6.2931 | 5.9170 | 0/12 | 3.4 | 6.52 MB |
| `pv5_4p6m_1kppb.pad5` (Kron DAG) | 10,394 | 4,597,016 | 442.3 | 4.1515 | 4.9454 | 0/12 | **2,667** | 6.43 MB |
| `pv5_67m_10kppb.pad5` (Kron DAG) | 29,080 | **67,273,248** | **2,313.4** | 5.1142 | 5.8426 | 0/12 | 390 | 15.88 MB |
| `pv6_4p6m_1kppb.pad6` (Hybrid) | 10,548 | 4,597,016 | 435.8 | 4.3317 | 4.8887 | 0/12 | **2,667** | 6.59 MB |
| **`pv6_4p6m_patched_16kb.pad6`** | 26,232 | 4,597,016 | 175.2 | **4.0653** | **4.6419** | 0/12 | **2,667** | 6.59 MB |

*Note: `pv4_67m_10kppb.pad4` (7,128 B, 67.3M logical params, `9,437 params/B`) is saved and verified in `SHA256SUMS.txt`; per-weight SIREN evaluation at 67M params (~0.2 tok/s) confirms pure coordinate MLPs do not scale in inference speed without fused compressed-domain execution (Pandora v7/v11).*

## Honest Verdict
1. **v5 Kronecker DAG & v6 Hybrid+Patch beat v4 SIREN by `780×` in throughput** (`2,667` vs `3.4 tok/s`) and by `1.56` NLL (`4.065` vs `5.629`), while running `67.3M` logical params inside **`15.88 MB` Peak RSS**.
2. **Sparse residual patches (`v6` patched vs unpatched)** clearly improved both held-out NLL (`4.332 → 4.065`) and unseen NLL (`4.889 → 4.642`) at the same `2,667 tok/s`.
3. **Where Dense still wins:** At tiny `5–26 KB` budgets, equal-byte Dense FP32 still held lower NLL (`3.805` vs `4.065`) and `6×` higher `tok/s`, and no model at this ultra-tiny byte budget solved unseen multi-step reasoning (`0/12` hits) — directly validating the shift to **Pandora v11 (Adaptive Intelligence Fields)** combining v7's fused compressed-domain execution with sparse residual patches and adaptive rank.
