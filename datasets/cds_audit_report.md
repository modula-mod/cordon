# Cordon Dataset-01 — Upstream Licence & Provenance Audit Report (Scaled ~100 MB)

**Audited:** 2026-12-28 UTC  
**Policy:** Public Domain, CC0-1.0, and verified CC-BY only. No CC-BY-SA, NC, ND, uncertain upstream rights, Wikipedia prose, gated datasets without access, official eval/test splits, or Cordon sealed batteries.

## Summary (17 Audited Sources: 11 Admitted, 6 Rejected)

| # | Source | Upstream Licence | Language | Origin Class | Decision | Reason / Scope |
|---:|---|---|---|---|---|---|
| 1 | `PleIAs/English-PD` | Public Domain (EU/Berne) | `en` | `human` | **ADMITTED** | Bounded shard `0790.parquet` (66 MB, 180 books, 24 MB unpacked); 20,427 clean chunks admitted, 1,911 OCR/PII/dup rejected |
| 2 | `local/english-library-pd` | Public Domain (pre-1928) | `en` | `human` | **ADMITTED** | 10,697 clean chunks admitted, `heldout.txt`/`audit.txt` excluded |
| 3 | `allenai/qasper` | CC-BY-4.0 | `en` | `human` | **ADMITTED** | `train` only; 603 QA pairs admitted |
| 4 | `mihailgribov/olympiad_style_integer_math_problems` | CC-BY-4.0 | `en` | `procedural` | **ADMITTED** | Full 59,486-row parquet; 90% train split (53,099 rows, 31,779 packed), 10% holdout (5,948 rows) strictly excluded |
| 5 | `reasoning-core/procedural-pile` | CC-BY-4.0 | `en` | `procedural` | **ADMITTED** | Train shard `0098.parquet` (30 MB, 42,629 rows, 26,632 packed); `test` split excluded |
| 6 | `reasoning-core/symbolic-reasoning-env` | CC-BY-4.0 | `en` | `procedural` | **ADMITTED** | `train` only; 497 admitted |
| 7 | `AIML-TUDA/SLR-Bench` | CC-BY-4.0 | `en` | `procedural` | **ADMITTED** | `v1-All/train` only |
| 8 | `GEM/Taskmaster` | CC-BY-4.0 | `en` | `human` | **ADMITTED** | `train.csv`; 6,465 admitted, 30 PII/dup rejected |
| 9 | `3nesdeniz/english-daily-dialogues-10k` | CC-BY-4.0 | `en` | `procedural_template` | **ADMITTED** | Full `train` parquet (7,878 dialogues, 3,937 packed) |
| 10 | `google-research-datasets/mbpp` | CC-BY-4.0 | `en` | `human -> .cor AKI` | **ADMITTED** | `full/train`; 376 admitted, 3 rejected (incl. AKI bad-solution reject) |
| 11 | `wikidata/cc0-entities` | CC0-1.0 | `en` | `structured_kb` | **ADMITTED** | 50 Nodus knowledge atoms only (zero Wikipedia prose) |
| 12 | `mainlp/LogicSkills` | CC-BY-4.0 (gated) | `en` | `unknown` | **REJECTED** | `REJECT_GATED_NO_ACCESS` (HTTP 401) |
| 13 | `PleIAs/common_corpus` | Mixed (incl. Wikipedia) | `multi` | `human` | **REJECTED (BULK)** | `REJECT_WIKIPEDIA_OPENWEB_BULK` |
| 14 | `swan07/math-tiers` | CC-BY-4.0 (claimed; RedPajama-Book) | `en` | `mixed` | **REJECTED** | `REJECT_UPSTREAM_REDPAJAMA_UNCERTAIN_RIGHTS` |
| 15 | `perrabyte/crystal_mathematics` | CC0-1.0 (claimed; empty README) | `en` | `unknown` | **REJECTED** | `REJECT_UNVERIFIABLE_EMPTY_PROVENANCE` |
| 16 | `nvidia/Nemotron-Math-v2` | CC-BY-4.0 + CC-BY-SA-4.0 | `en` | `mixed` | **REJECTED** | `REJECT_CC_BY_SA_EXCLUDED` |
| 17 | `cerebras/TAT-QA-Arithmetic-CoT` | CC-BY-NC-4.0 | `en` | `external_model_quarantined` | **REJECTED** | `REJECT_CC_BY_NC_AND_EXTERNAL_COT` |
