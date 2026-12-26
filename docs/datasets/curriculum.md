# Dataset card — instruction curriculum v1

- **File:** `datasets/prepared/curriculum.txt`
- **Bytes:** 425,416 · **sha256:** `9b5ca94bc7d702eadbbaa45c2b17c21e071054eb3f4c5fe06f45960b65c7caa7`
- **Examples:** 4,500 — comprehension Q&A 1,100, arithmetic
  1,300, structured reasoning 1,200, instruction following 900
- **Generator:** `tools/curriculum.cor` (Cordon-native,
  deterministic fixed-seed; regenerate with
  `curriculum --out datasets/prepared/curriculum.txt`)
- **Purpose (Andrei, 2026-12-26):** the books teach language
  prediction; this curriculum teaches the *skills* the
  genqual batteries probe — answering questions, arithmetic,
  structured reasoning, following instructions — so the two
  are no longer expected from one signal.
- **Exclusions:** genqual-1 and genqual-2 content is excluded
  by construction (disjoint names, objects, facts and operand
  pairs) and by a generator self-check over 22 battery
  fragments: `CURRICULUM EXCLUSION CHECK: PASS`. The batteries
  test trained skills on unseen instances; genqual-2 remains
  the sealed independent audit.
- **Use:** mixed with the book library for instruction-aware
  training runs; never an evaluation corpus.
