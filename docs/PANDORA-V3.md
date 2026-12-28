# Pandora v3 — Learned Weight-Program Synthesis (Shared Basis Bank + Hypernetwork)

**Branch:** `cordon-pandora/v3-hypernet` (from `c67c49b`) · **Implementation:** 100% pure `.cor` (`pandora/pandora_v3.cor`, `pandora/pandora_v3_cli.cor`, `tests/pandora_v3_proofs.cor`) · Not pushed, not deployed, Stress Point v2.0 untouched.

Every layer's weights are synthesised at run time from a shared cross-layer low-rank basis bank (U, V, B mixing cores per group) and a small hypernetwork that maps a learned layer coordinate to mixing coefficients, diagonal and input/output scales. Inference runs in basis space and never materialises a dense weight matrix. `.pad3` = int8 + row-scale + Huffman bases/cores, fp16 hypernet, trailing 64-bit FNV-1a checksum.

## 1. Proofs — 5/5 PASS (`build/pandora-v3-proofs`, re-run 28 Dec 2026 14:49 GMT, log `runs/pandora_v3/profiles/proofs.txt`)

| # | Proof | Measurement | Status |
|---|---|---|---|
| 1 | Finite-difference gradcheck (21 tensors: basis + hypernet + delta-rule gates) | max_rel = 6.04e-3 | PASS |
| 2 | Factored basis-space forward vs explicit materialised InfModel | max_abs_diff = 3.28e-7 (< 1e-4) | PASS |
| 3 | `.pad3` round-trip (int8+Huffman+wte_vq) + 1-bit tamper rejection | 1,760 B, vq_equiv = 2.24e-7, tamper rejected | PASS |
| 4 | Born-compressed training lowers CE | 2.7698 -> 1.4861 | PASS |
| 5 | Dense int8+Huffman `.di8` round-trip + tamper rejection | 1,729 B, tamper rejected | PASS |

## 2. Four-Gate comparison (cold process, `OMP_NUM_THREADS=1 nice -n 15`)

**Eval slice:** every row uses the same `runs/pandora_v3/heldout_1k.txt` = first **1,024 bytes** of `datasets/eval/heldout.txt` (byte-identical prefix). A 4,096-byte slice (`heldout_4k.txt`) was also run for every tier through 5,000 params/byte (logs `profiles/*.4k.txt`); it ranks the models the same way. Unseen probe = the built-in 20-item high-entropy micro-suite (arithmetic, `.cor` code, formal logic, in-context recall; 64 target tokens), top-1 token accuracy. tok/s = single-token decode. Peak RSS = `VmHWM` read before the held-out pass. Params/byte = logical params / exact file bytes.

| Model | File | Exact bytes | Logical params | Params/B | Held-out NLL (1 KB) | Probe acc (probe NLL) | Decode tok/s | Peak RSS |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| Dense 256 KB fp32 | dense_256k_fp32.cinf | 257,140 | 63,248 | 0.25 | 5.6279 | **14.1%** (4.998) | **42,667** | **6.3 MB** |
| Dense 256 KB int8 | dense_256k_i8.di8 | 254,029 | 255,296 | 1.00 | **5.5176** | 12.5% (4.868) | 17,067 | 7.1 MB |
| Dense 512 KB fp32 | dense_512k_fp32.cinf | 531,796 | 131,912 | 0.25 | **5.4322** | 7.8% (4.890) | 28,444 | 7.8 MB |
| Dense 512 KB int8 | dense_512k_i8.di8 | 517,508 | 535,096 | 1.03 | 5.5767 | 4.7% (4.851) | 8,000 | 9.5 MB |
| Dense 1 MB fp32 | dense_1mb_fp32.cinf | 1,025,332 | 255,296 | 0.25 | 5.5179 | 12.5% (4.871) | 17,067 | 9.8 MB |
| Dense 1 MB int8 | dense_1mb_i8.di8 | 990,382 | 1,044,888 | 1.06 | 5.6664 | 12.5% (4.992) | 4,741 | 13.6 MB |
| Pandora v3 50 ppb (256 KB) | pv3_256k_50ppb.pad3 | 255,143 | 12,296,576 | 48.2 | 5.7452 | 3.1% (5.474) | 640 | 13.4 MB |
| Pandora v3 50 ppb lr1.5 (256 KB) | pv3_256k_50ppb_lr15.pad3 | 255,273 | 12,296,576 | 48.2 | 5.7474 | 0.0% (5.434) | 670 | 13.4 MB |
| Pandora v3 50 ppb (512 KB) | pv3_512k_50ppb.pad3 | 487,041 | 25,705,440 | 52.8 | 5.7438 | 0.0% (5.794) | 298 | 19.2 MB |
| Pandora v3 50 ppb lr1.5 (512 KB) | pv3_512k_50ppb_lr15.pad3 | 483,327 | 25,705,440 | 53.2 | 5.7716 | 4.7% (5.441) | 288 | 19.3 MB |
| Pandora v3 45 ppb (1 MB tier) | pv3_1mb_45ppb.pad3 | 780,111 | 42,854,976 | 54.9 | 5.7483 | 3.1% (5.091) | 152 | 26.7 MB |
| Pandora v3 500 ppb | pv3_256k_500ppb.pad3 | 209,795 | 121,185,088 | 577.6 | 5.8842 | 0.0% (5.714) | 203 | 44.0 MB |
| Pandora v3 5,000 ppb | pv3_256k_5kppb.pad3 | 253,339 | 1,344,276,480 | 5,306 | 6.2915 | 4.7% (6.081) | 28.9 | 296.0 MB |
| Pandora v3 50,000 ppb | pv3_256k_50kppb.pad3 | 304,110 | 13,969,659,904 | 45,936 | 6.6760 | 0.0% (6.642) | 6.3 | 1,161.8 MB |
| Pandora v3 100,000 ppb | pv3_256k_100kppb.pad3 | 319,864 | 35,720,012,800 (computed) | 111,673 | **not measured** | 0.0% (7.252) | not measured | > 4.5 GB in held-out pass |

**100,000 ppb note.** The micro-suite finished (0/64, probe NLL 7.2519). The held-out NLL pass then allocates chunk activation buffers for all 448 layers (L=448, D=2048, MLP=10,240; delta-rule state history alone is ~16 MB per even layer). The first attempt reached ~10.4 GB RSS and was OOM-killed by the kernel at 14:59 GMT; a second guarded attempt was stopped by a watchdog at 4.59 GB. So no held-out NLL, tok/s or VmHWM line exists for this tier. Its logical-param count was computed from the stored config with the same `inf_param_count` formula the CLI uses (the CLI only prints it at the end).

## 3. Verdict across the 50 -> 100,000 params/byte ladder

- **Where weight synthesis wins:** storage density only. One ~250–320 KB file describes 12M to 35.7B logical parameters (0.15 down to ~0.0001 bits/param), and proofs 1–2 show the synthesised network is exactly the network you compute with (3.3e-7 vs materialised). That is a real, verified result.
- **Where Dense wins:** everything that measures capability or cost. At equal bytes, every dense baseline beats every Pandora v3 tier on held-out NLL (best dense 5.43 vs best v3 5.74) and on the unseen probe (dense 4.7–14.1% vs v3 0–4.7%). Dense also decodes 25–6,800x faster and uses less RAM.
- **More logical params made it worse, not better:** held-out NLL rises steadily 5.75 (50) -> 5.88 (500) -> 6.29 (5k) -> 6.68 (50k), and probe NLL 5.47 -> 5.71 -> 6.08 -> 6.64 -> 7.25 (100k). The extra parameters are generated from the same ~0.2M program parameters, so they add depth and compute but no information, and deeper models trained for the same short budget fit worse.
- **Cost at 50k–100k ppb:** at 50k ppb, NLL is +1.24 nats worse than Dense 512 KB fp32, decoding is ~4,500x slower (6.3 vs 28,444 tok/s) and RAM is ~150x larger (1.16 GB vs 7.8 MB). At 100k ppb the held-out eval cannot finish on this 16 GB box.
- **Bottom line:** params/byte is not a proxy for intelligence. Pandora v3 is a correct compressed-representation engine, but at these training budgets it preserves less capability per byte than plain dense weights. Next steps: train the 50 ppb tier longer or distil it from a strong teacher (the RC5 50M), and make the held-out eval streaming so the deep tiers can be measured.

## 4. Artefacts

Checksums: `runs/pandora_v3/SHA256SUMS.txt` (all `.pad3`, `.cinf`, `.di8`, eval slices, sources). Raw profile logs: `runs/pandora_v3/profiles/`. Binary artefacts are git-ignored (same policy as Pandora v2); the checksums and logs are committed.
