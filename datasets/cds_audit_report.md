# Cordon Dataset-01 — Upstream Licence & Contamination Audit Report

**Audited:** 2026-12-28 UTC  
**Policy:** Accept ONLY verified **Public Domain**, **CC0-1.0**, or **CC-BY** material after checking upstream rights/cards/manifests (never HF tag alone). Explicitly exclude CC-BY-SA, NC, ND, uncertain rights, Wikipedia-derived prose, gated datasets without access, official validation/test splits, and Cordon sealed evaluation batteries.

## Summary Table

| # | Source | Upstream Licence | Origin Class | Decision | Splits Admitted / Reason |
| :--- | :--- | :--- | :--- | :--- | :--- |
| 1 | `reasoning-core/symbolic-reasoning-env` | CC-BY-4.0 (verified) | `procedural` | **ADMITTED** | `train` slice only (`test` excluded) |
| 2 | `mainlp/LogicSkills` | CC-BY-4.0 (gated) | `unknown` | **REJECTED** | `GATED_NO_ACCESS` (`gated=auto`, HTTP 401) |
| 3 | `AIML-TUDA/SLR-Bench` | CC-BY-4.0 (verified) | `procedural` | **ADMITTED** | `v1-All/train` slice only (`val/test` excluded) |
| 4 | `mihailgribov/olympiad_style_integer_math_problems` | CC-BY-4.0 (verified) | `procedural` | **ADMITTED** | Deterministic 90% train slice of `ready.jsonl` (10% holdout excluded) |
| 5 | `google-research-datasets/mbpp` | CC-BY-4.0 (verified) | `human` | **ADMITTED** | `full/train` (374 tasks) -> verified `.cor` translations (`test/val/prompt` excluded) |
| 6 | `allenai/qasper` | CC-BY-4.0 (verified) | `human` | **ADMITTED** | `qasper-train-v0.3.json` only (`dev/test` excluded) |
| 7 | `GEM/Taskmaster` | CC-BY-4.0 (verified) | `human` | **ADMITTED** | Bounded 8 MB slice of `train.csv` only (`dev/test` excluded) |
| 8 | `3nesdeniz/english-daily-dialogues-10k` | CC-BY-4.0 (verified) | `procedural_template` | **ADMITTED** | `train` slice only; explicitly separated from human prose (`val/test` excluded) |
| 9 | `PleIAs/English-PD` | Public Domain (pre-1884) | `human` | **DEFERRED** | Licence verified PD, but 850 MB/shard exceeds pilot bounded-download cap |
| 10 | `PleIAs/common_corpus` | Mixed (incl. Wikipedia OpenWeb) | `human` | **REJECTED (BULK)** | Contains 88.5B Wikipedia tokens (OpenWeb) & Wikisource; per-record licence gate required |
| 11 | `Wikidata CC0` | CC0-1.0 (verified) | `structured_kb` | **ADMITTED (NODUS)** | Structured entity facts only; Wikipedia prose strictly excluded |
| 12 | `local/english-library-pd` | Public Domain (pre-1928) | `human` | **ADMITTED** | `datasets/prepared/english-library.txt` (`heldout.txt` & `audit.txt` excluded) |

## Enforcement in Native `.cor` Compiler
All licence, Wikipedia, PII, OCR-corruption, exact/near-duplicate, and sealed-eval contamination checks are enforced natively inside `dataset/cds_import.cor` and proven in `tests/cds_proofs.cor`.
