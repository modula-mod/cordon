# Pandora DB — changelog

The live database on the VPS (/srv/pandora-db) records every content
change here. Adding a source never requires retraining or a service
code change: prepare the text with the Cordon dataset tool, add its
manifest row, re-run tools/pandora_build.cor (the eval-exclusion gate
runs on every build), restart the pandora-db service, verify.

## v1 — 2026-12-29 13:25 UTC (initial build)
- Sources: 105 (Webster's 1913 atoms + 104 Library v2 texts).
- 102,751 atoms · 82,651 concepts · 19,867 synonym links ·
  102,265 chunks · 94,655 terms · 8,606,892 postings.
- Exclusion gate PASS; content probes 0/0.
- Data hashes in /srv/pandora-db/data/BUILD.txt.

## Update 1 — 2026-12-29 14:42 UTC: + Meditations (pg2680)
- Source: Meditations, Marcus Aurelius, George Long translation.
  Project Gutenberg #2680. Licence: public domain.
  Domain: reasoning. Era: ancient (trans. 19th c.).
- Raw file sha256 6977474f82a39dd88a4af31a59504821658174d33c177732c54357e4d680b96c
  (425,304 B, kept at /srv/pandora-db/staging/incoming/pg2680-raw.txt).
- Prepared with tools/dataset.cor (the standard Library v2 rules):
  402,979 B, sha256 05e14b05dfb2dec478b489e50bbf2526b325975ef1a515dd0b3bba7174a9fdbb.
- Rebuild via tools/pandora_build.cor; exclusion gate PASS again
  (106 inputs hashed, 0 eval matches, probes 0/0).
- After: 106 sources · 102,731 chunks (+466) · 94,813 terms ·
  8,645,298 postings. Previous data kept at /srv/pandora-db/data.bak-v1.
- Verified live: "impediment to action advances action" returns the
  new source as the top hit (chunk pg2680:102524) with provenance.
- Coverage re-measured after the update (tests/pandora/probes.txt):
  answerable 23/32 (atoms 16/16, passages 7/16), abstain-correct 3/8 —
  unchanged by the addition.
