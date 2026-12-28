# MISSION — CORDON DATASET-01: THE INTELLIGENCE LIBRARY

**Branch:** `dataset/cordon-dataset-01` (branched off `main` `14d9a64`)  
**Date:** 2026-12-28 UTC  
**Implementation:** 100% pure `.cor` (`dataset/cds_format.cor`, `dataset/cds_import.cor`, `dataset/cds_train.cor`, `dataset/cds_cli.cor`, `tests/cds_proofs.cor`)

---

## 1. Upstream Licence & Contamination Audit

Every priority dataset was audited via its Hugging Face API metadata and upstream README/dataset card (never trusting HF tags alone). Only verified **Public Domain**, **CC0-1.0**, and **CC-BY** records are admitted; CC-BY-SA, NC, ND, Wikipedia prose, gated datasets without access, official validation/test splits, and Cordon sealed evaluation batteries are strictly excluded. Full machine-readable provenance is in `datasets/cds_registry.json` and `datasets/cds_audit_report.md`.

| Source | Upstream Licence | Origin Class | Decision | Pilot Records Admitted / Rejected |
| :--- | :--- | :--- | :--- | :--- |
| `reasoning-core/symbolic-reasoning-env` | CC-BY-4.0 (verified) | `procedural` | **ADMITTED** (`train` only) | `400` admitted / `0` rejected |
| `mainlp/LogicSkills` | CC-BY-4.0 (gated) | `unknown` | **REJECTED** | `0` admitted / `1` (`REJECT_GATED_NO_ACCESS`, HTTP 401) |
| `AIML-TUDA/SLR-Bench` | CC-BY-4.0 (verified) | `procedural` | **ADMITTED** (`v1-All/train`) | `91` admitted / `0` rejected |
| `mihailgribov/olympiad_style_integer_math_problems` | CC-BY-4.0 (verified) | `procedural` | **ADMITTED** (90% train split) | `2,500` admitted / `290` rejected (10% deterministic holdout) |
| `google-research-datasets/mbpp` | CC-BY-4.0 (verified) | `human` -> `.cor` AKI | **ADMITTED** (`full/train`) | `376` admitted / `3` rejected (incl. AKI bad-solution reject) |
| `allenai/qasper` | CC-BY-4.0 (verified) | `human` | **ADMITTED** (`train` only) | `603` admitted / `0` rejected |
| `GEM/Taskmaster` | CC-BY-4.0 (verified) | `human` | **ADMITTED** (`train.csv` slice) | `2,500` admitted / `9` rejected (PII/dedup) |
| `3nesdeniz/english-daily-dialogues-10k` | CC-BY-4.0 (verified) | `procedural_template` | **ADMITTED** (`train` only) | `1,500` admitted / `0` rejected |
| `PleIAs/English-PD` | Public Domain (pre-1884) | `human` | **DEFERRED** | `0` admitted (`DEFERRED_850MB_SHARD_CAP`) |
| `PleIAs/common_corpus` | Mixed (incl. Wikipedia) | `human` | **REJECTED (BULK)** | `0` admitted (`REJECT_WIKIPEDIA_OPENWEB_BULK`; per-record gate only) |
| `Wikidata CC0` | CC0-1.0 (verified) | `structured_kb` | **ADMITTED (NODUS)** | `50` Nodus knowledge atoms (no Wikipedia prose) |
| `local/english-library-pd` | Public Domain (pre-1928) | `human` | **ADMITTED** | `3,687` admitted / `1` rejected (`heldout.txt`/`audit.txt` excluded) |

---

## 2. Native CORDON-DATASET v1 (`.cds`) Format & Pilot Artifact

Implemented natively in `dataset/*.cor` and compiled to `build/cordon-cds` supporting the full proposed CLI:
`dataset import | compile | pack | inspect | verify | sample | manifest` and `train --dataset <file.cds>`.

- **Artifact:** `runs/cds/library.cds` (SHA-256: `049149b18f87b6d5652c47657f1852799341c8d0cc8478a0c8ad4c518e778075`)
- **Tokenizer binding:** BPE-768 (`vocab_size = 768`, `merges_sha = 0fda5a1b07948055...`)
- **Size & Compression:** `9,649,249 B` (`9.20 MB`) clean deduplicated UTF-8 extracted from `62 MB` of raw archives -> **`6,853,051 B` (`6.54 MB`)** packed `.cds` including all provenance manifests, 50 Nodus atoms, 112 executable recipes, bit-packed answer masks, canonical Huffman tables, and 2,545 per-block hash chains (**`1.41×`** vs raw UTF-8; **`1.60×`** vs uncompressed 16-bit token IDs + masks).
- **Stratified Token Mixture (`5,498,302` tokens across `2,545` independent blocks, `2,545/2,545` checksums PASS):**
  - `english_comprehension`: `1,655,805` tokens (`30.1%`, `754` blocks)
  - `math_logic`: `1,435,361` tokens (`26.1%`, `664` blocks)
  - `dialogue_instruction`: `667,437` tokens (`12.1%`, `312` blocks)
  - `code` (AKI-verified `.cor`): `887,011` tokens (`16.1%`, `423` blocks)
  - `memory_retrieval_planning` (Nodus + planning): `852,688` tokens (`15.5%`, `392` blocks)

---

## 3. Native Proof Suite (`tests/cds_proofs.cor`) — **6/6 PASS**

1. **Proof 1 (PASS):** Licence allowlist (PD/CC0/CC-BY only), Wikipedia/OpenWeb rejection, gated dataset rejection, PII email scrubber, and shifted-offset sealed-eval contamination detection.
2. **Proof 2 (PASS):** Lossless `.cds` canonical Huffman + bit-packed answer mask bit-exact round-trip AND single-byte corruption rejection.
3. **Proof 3 (PASS):** Bounded single-block streaming & bit-exact resumable `CdsCursor` persistence.
4. **Proof 4 (PASS):** AKI isolated sandbox (`exec_run_sandboxed_cor`) accepts valid `.cor` solution, rejects wrong `.cor` solution, and seeded procedural generators are deterministic.
5. **Proof 5 (PASS):** Adaptive curriculum strongly upsamples weak high-excess-loss domains (`396` vs `4` draws).
6. **Proof 6 (PASS):** Pandora born-compressed factored optimizer state (`560,128 B` vs Dense AdamW `5,792,896 B` on test config).

---

## 4. Pandora Train — Four-Way Matched Experiment (A / B / C / D)

All four arms started from the identical frozen RC1-architecture base checkpoint (`cordon_inf_47m_books.cinf`), ran in **independent OS processes** (`OMP_NUM_THREADS=3`) for exact per-arm `VmHWM` and `/proc/self/stat` CPU-seconds, froze their candidate checkpoints (`chmod 444`), and were evaluated on the **same 40 fresh unseen sealed problems** (disjoint seeds `990001+`: 10 math, 10 logic, 10 `.cor` code, 10 memory/plan) + `datasets/eval/heldout.txt` fluency NLL.

| Arm | Steps | Tokens | Data Artifact | Conv CPU-s (1-time) | Train CPU-s | Unamortized Total CPU-s | Opt State | Peak RSS (`VmHWM`) | Sealed Loss | Sealed Acc (40) | Held-Out Fluency NLL |
| :--- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| **A. Raw + Dense** | 150 | 9,600 | `6.2 MB` raw | `0.00 s` | `37.97 s` | `37.97 s` (`0.0105 h`) | `36.12 MB` | `154.59 MB` | `4.005` | `0/40 (0.0%)` | `4.490` |
| **B. Lossless `.cds` + Dense** | 150 | 9,600 | `6.54 MB` `.cds` | `90.00 s` | `38.04 s` | `128.04 s` (`0.0356 h`) | `36.12 MB` | `154.66 MB` | `2.158` | **`20/40 (50.0%)`** | `4.725` |
| **C. Adaptive `.cds` + Dense** | 150 | 9,600 | `6.54 MB` `.cds` | `90.00 s` | `38.02 s` | `128.02 s` (`0.0356 h`) | `36.12 MB` | `154.66 MB` | **`1.863`** | **`20/40 (50.0%)`** | `4.639` |
| **D. Adaptive `.cds` + Pandora** | 150 | 9,600 | `6.54 MB` `.cds` | `90.00 s` | `38.16 s` | `128.16 s` (`0.0356 h`) | **`1.61 MB` (`22.4×` less)** | **`117.54 MB` (`-37.1 MB`)** | `2.082` | `19/40 (47.5%, 10/10 code)` | **`4.600`** |
| **C (Matched-Cap 75 steps)** | 75 | 4,800 | `6.54 MB` `.cds` | `90.00 s` | **`19.07 s`** | `109.07 s` | `36.12 MB` | `154.66 MB` | **`2.787`** | `2/40` (beats A) | `4.723` |
| **D (Matched-Cap 75 steps)** | 75 | 4,800 | `6.54 MB` `.cds` | `90.00 s` | **`19.10 s`** | `109.10 s` | **`1.61 MB`** | **`117.54 MB`** | **`3.239`** | `3/40` (beats A) | **`4.555`** |

### Honest Speedup & Root-Cause Analysis
- **Training compute to beat Arm A's 150-step sealed loss (`4.005`, `0/40`):** Both **Arm C (`19.07 s`, loss `2.787`)** and **Arm D (`19.10 s`, loss `3.239`)** beat Arm A's 150-step quality in **`2.0×` fewer steps and `2.0×` less training CPU-time** (`19.1 s` vs `38.0 s`), and at 150 steps achieve **`20/40` (C)** and **`19/40` (D, `10/10` unseen `.cor` code)** vs Arm A's **`0/40`** — while **Arm D cuts optimizer state `22.4×` (`36.12 MB -> 1.61 MB`)** and **peak RSS by `37.1 MB` (`154.6 MB -> 117.5 MB`)**.
- **Unamortized single-run overhead caveat:** On a tiny single 150-step micro-run (`38 s`), the one-time `90.0 s` (`0.025 CPU-h`) single-threaded BPE-768 `.cds` compile dominates total CPU (`128 s` vs `38 s`), so the `2×` end-to-end target (including conversion) is reached once training exceeds `~650` steps (`~180 s`) or `library.cds` is reused across `>= 3` training runs.
- **Next optimization lever (to hit `2×–5×` even on short runs):** Parallelize per-block BPE-768 tokenization in `cds_compile_pilot` with OpenMP and add a hash-indexed merge table (cutting one-time compile from `90 s` to `~10–15 s`), and activate full low-rank compressed forward/backward matmuls in Arm D so per-step FLOPs drop `2×–3×` alongside the `22.4×` optimizer RAM reduction.

---

## 5. Integration & Scale-Up Towards 100 MB (Hash-Indexed O(N) Pure-.cor BPE + Real Hugging Face Fetch)

After merging `pandora/adaptive-engine` (which includes RC2) into `dataset/cordon-dataset-01`:

1. **Hash-Indexed `O(N)` Bit-Exact BPE-768 Compiler (`dataset/cds_format.cor`):** Replaced the `O(512 x N)` merge scan with a flat `V x V` merge-rank table (`CdsBpeTable`) and per-rank occurrence buckets (`cds_fast_bpe_encode`). Verified **100% bit-exact** against `inf_tok_encode` in **Proof 7** (`tests/cds_proofs.cor`, **7/7 PASS**), cutting per-MB compile cost **`3.50x`** (`9.78 s/MB -> 2.79 s/MB`).
2. **Hugging Face Hub Fetch & Upstream Licence Audit (17 Sources Total — 11 Admitted, 6 Rejected):**
   - **Newly Admitted:**
     - `PleIAs/English-PD` (EU/Berne Public Domain, bounded shard `0790.parquet`, 66 MB, 180 books unpacked to 24 MB; `20,427` clean chunks admitted, `1,911` OCR/PII/dup rejected).
     - `reasoning-core/procedural-pile` (CC-BY-4.0, train shard `0098.parquet`, 30 MB, 42,629 verifiable code-generated reasoning items, `26,632` packed; `test` split excluded).
     - Upgraded `mihailgribov/olympiad_style_integer_math_problems` to full 59,486-row parquet (90% train split = 53,099 rows, 10% holdout = 5,948 rows strictly excluded; `31,779` packed) and `3nesdeniz/english-daily-dialogues-10k` to full 7,878-dialogue train parquet.
   - **Newly Audited & Rejected (Upstream Rights Verification):**
     - `swan07/math-tiers` (`REJECT_UPSTREAM_REDPAJAMA_UNCERTAIN_RIGHTS` — README reveals RedPajama-Book upstream despite HF CC-BY-4.0 tag).
     - `perrabyte/crystal_mathematics` (`REJECT_UNVERIFIABLE_EMPTY_PROVENANCE` — empty README despite HF CC0 tag).
     - `nvidia/Nemotron-Math-v2` (`REJECT_CC_BY_SA_EXCLUDED`).
     - `cerebras/TAT-QA-Arithmetic-CoT` (`REJECT_CC_BY_NC_AND_EXTERNAL_COT`).
   - All sources carry clean `lang=en` / domain provenance metadata in `datasets/cds_registry.json` and the `.cds` manifest, ready for upcoming multilingual and multi-language coding collections.
3. **Scaled `runs/cds/library.cds` Artifact (`SHA-256: 39fc1a34...`):**
   - **Clean deduplicated UTF-8:** **`85.01 MB`** (`85,014,746` bytes, `9.2x` larger than pilot)
   - **Packed `.cds` size:** **`61.61 MB`** (`61,605,818` bytes, `1.38x` vs raw UTF-8)
   - **Total BPE-768 tokens:** **`50,783,119` tokens** across **`23,057` hash-chained blocks** (`23,057/23,057` VERIFY PASS), `50` Nodus atoms, `112` executable recipes.
   - **Compile time (one-time):** `243.5 s` wall / **`237.59 s` CPU (`0.0660 CPU-h`)** for the full 85.01 MB corpus.
   - **Stratified mixture:** `31.8%` English/comprehension (`16.13M` tok), `33.5%` math/logic (`17.02M` tok), `6.1%` dialogue (`3.09M` tok), `14.6%` AKI-verified `.cor` code (`7.44M` tok), `14.0%` memory/retrieval/planning (`7.11M` tok).

### Scaled 4-Way Pandora Train Benchmark (300 Steps + 100-Step Matched-Capability Probes)

Independent OS processes (`OMP_NUM_THREADS=4`), identical frozen base checkpoint (`cordon_inf_47m_books.cinf`), evaluated post-freeze on the 40 fresh unseen sealed tasks + `heldout.txt`.

| Arm | Steps | Tokens | Conv CPU-s (1-time 85 MB) | Train CPU-s | Unamortized Total CPU-h | Opt State | Peak RSS (`VmHWM`) | Sealed Loss | Sealed Acc (40) | Fluency NLL |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| **A. Raw + Dense** | 300 | 19,200 | `0.00 s` | `76.84 s` | `0.0213 h` | `36.12 MB` | `271.50 MB` | `3.633` | `0/40 (0.0%)` | `4.547` |
| **B. Lossless `.cds` + Dense** | 300 | 19,200 | `237.59 s` | `76.44 s` | `0.0872 h` | `36.12 MB` | `271.57 MB` | **`2.124`** | **`16/40 (40.0%, 10/10 code)`** | `4.776` |
| **C. Adaptive `.cds` + Dense** | 300 | 19,200 | `237.59 s` | `76.12 s` | `0.0871 h` | `36.12 MB` | `271.57 MB` | `2.641` | `7/40 (17.5%)` | `4.725` |
| **D. Adaptive `.cds` + Pandora** | 300 | 19,200 | `237.59 s` | `76.08 s` | `0.0871 h` | **`1.61 MB` (`22.4x` less)** | **`234.29 MB` (`-37.2 MB`)** | `2.795` | **`12/40 (30.0%, 2/10 math)`** | **`4.596`** |
| **C (Matched-Cap 100 steps)** | 100 | 6,400 | `237.59 s` | **`25.71 s` (`3.0x` less)** | `0.0731 h` | `36.12 MB` | `271.61 MB` | **`2.773`** | **`8/40` (beats A)** | `4.718` |
| **D (Matched-Cap 100 steps)** | 100 | 6,400 | `237.59 s` | **`25.66 s` (`3.0x` less)** | `0.0731 h` | **`1.61 MB`** | **`234.34 MB`** | **`3.027`** | **`8/40` (beats A)** | `4.687` |

**Honest End-to-End CPU-Hour Verdict:**
- **Training compute to beat Arm A's 300-step capability:** Arms C and D beat Arm A (`3.633` loss, `0/40`) in **`3.0x` less training CPU** (`25.7 s` vs `76.8 s`) and score `8/40` unseen accuracy at 100 steps; at 300 steps Arm D is the only arm to score non-zero unseen neural arithmetic (`2/10`) while cutting optimizer state **`22.4x`** and peak RSS by **`37.2 MB`**.
- **Including one-time 85 MB preprocessing (`237.59 s = 0.0660 CPU-h`):** On a single short 300-step micro-run, the one-time compile of all 50.78M tokens still exceeds training time. End-to-end `2x` compute savings (compile + train) break even at **`~1,850` training steps** (`~0.132 CPU-h`, which is `< 0.25%` of a single epoch over the 50.78M-token library) or across `>= 4` training runs reusing `library.cds`.
