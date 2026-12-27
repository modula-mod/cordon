# Cordon Research Baselines — exp100 & exp1000 (Frozen 2026-12-27)

Immutable baseline archive of the 100 params/byte (`exp100`) and 1,000+ params/byte (`exp1000`) milestones on `datasets/prepared/english-books.txt` evaluated on `datasets/eval/heldout.txt` (768-vocab BPE unless marked Byte-256).

## exp100 Artifacts (996,864 logical params, MediumLM 4L/128w BPE-768)

| Artifact | Bytes (`stat -c%s`) | Total ppb | Model-only ppb | Loss (32w) |
|---|---:|---:|---:|---:|
| `exp100/baseline_dense.cmodel` | 7,983,587 | 0.12 | 0.12 | 4.4099 |
| `exp100/base_8b.cpak` | 1,006,540 | 0.99 | 1.00 | 4.4104 |
| `exp100/base_4bh.cpak` | 392,065 | 2.54 | 2.59 | 4.4649 |
| `exp100/base_2b.cpak` | 258,747 | 3.85 | 3.96 | 7.0276 |
| `exp100/base_1b.cpak` | 134,141 | 7.43 | 7.84 | 5.4792 |
| `exp100/arm1a_sparse985.c100` | 17,663 | 56.44 | 60.85 | 6.2546 |
| `exp100/arm1b_sparse991.c100` | 11,447 | 87.09 | 98.07 | 6.3137 |
| `exp100/arm1c_sparse993.c100` | 9,758 | 102.16 | 117.61 | 6.4700 |
| `exp100/arm2a_vq_b64k16.c100` | 9,938 | 100.31 | 115.16 | 5.8731 |
| `exp100/arm2b_vq_b128k32.c100` | 8,556 | 116.51 | 137.04 | 5.8617 |
| `exp100/arm3a_noprior_tern.c100` | 10,038 | 99.31 | 113.85 | 5.3480 |
| `exp100/arm3b_prior_tern.c100` | 10,030 | 99.39 | 113.95 | 5.3956 |
| `exp100/arm4a_prior_kd_tern.c100` | 10,049 | 99.20 | 113.71 | 5.3541 |
| `exp100/arm4b_prior_kd_quin.c100` | 9,917 | 100.52 | 115.44 | 5.3486 |
| `exp100/arm4c_extreme_kd_tern.c100` | 7,249 | 137.52 | 167.06 | 5.4931 |

## exp1000 Artifacts (self-contained `.c1000` with tokenizer)

| Artifact | Arch / Params | Bytes (`stat -c%s`) | Total ppb | Model-only ppb | Loss (32w) |
|---|---|---:|---:|---:|---:|
| `exp1000/armA1_med_1000ppb.c1000` | 4L/128w BPE-768 (996,864) | 2,275 | 438.18 | 1,003.89 | 6.0206 |
| `exp1000/armA2a_byte_1000ppb.c1000` | 5L/128w Byte-256 (1,063,040) | 992 | 1,071.61 | 1,071.61 | 3.0811 |
| `exp1000/armA2b_byte_extreme.c1000` | 5L/128w Byte-256 (1,063,040) | 696 | 1,527.36 | 1,527.36 | 3.4388 |
| `exp1000/armB1_10m_5lev.c1000` | 13L/256w BPE-768 (10,664,448) | 11,708 | 910.87 | 1,022.87 | 5.8965 |
| `exp1000/armB1_11m_6L384_tern.c1000` | 6L/384w BPE-768 (11,253,504) | 10,955 | 1,027.25 | 1,163.39 | 5.5713 |
| `exp1000/armB1_13m_tied_tern.c1000` | 4L/512w BPE-768 (13,422,336) | 9,509 | 1,411.54 | 1,631.50 | 5.7336 |
| `exp1000/armB2_11m_adapt_tern.c1000` | 6L/384w+adapt BPE-768 (11,253,504) | 10,228 | 1,100.26 | 1,257.94 | 5.3238 |
| `exp1000/armB2_11m_adapt_sub10k.c1000` | 6L/384w+adapt BPE-768 (11,253,504) | 10,061 | 1,118.53 | 1,281.87 | 5.4750 |
| `exp1000/armB3_11m_extreme_2000ppb.c1000` | 6L/384w BPE-768 (11,253,504) | 5,402 | 2,083.21 | 2,731.43 | 5.6117 |
| `exp1000/ref_byte_highrank.c1000` | 5L/128w Byte-256 reference | 19,505 | 54.50 | 54.50 | — |

Verification: run `sha256sum -c SHA256SUMS` inside this directory.
