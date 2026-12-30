# cert_diff port — differential fixtures and results

Language Programme Phase A, step 3: `tools/release/cert_diff.py`
ported to `tools/release/cert_diff.cor`, over the shared ACE
shape machinery in `tools/ace/ace_shape.cor` (harvest_names,
signature, load_tsv/unesc — ported from ace_diff.py / ace_gen.py
and reused unchanged by the ace_diff port). The Python original
was removed in the same commit, after the differential passed.

## Fixtures

Candidate corpora in house 7-field TSV format:
- `clean`: three items with novel structures/questions.
- `collide`: an exact structure-tag collision (`basket_total.v1`),
  a family-level collision (`share_split.custom`), a shape
  collision (a cert basket question's shape re-worn with
  different numbers), and a malformed `.txt` file (skipped with
  the note line).
- A `--structures` file carrying a cert tag (`unit_convert.v2`),
  a novel id, and an `_l`-suffixed family collision
  (`rect_geom_l2.custom`).
- A genqual directory, plus a candidate whose shape matches the
  genqual battery's (but no cert shape).

## Cases (7/7 identical — stdout and exit code)

1. clean candidate → CLEAN, exit 0.
2. colliding candidate → STRUCTURE + FAMILY + SHAPE lines, the
   skipped-file note, FAIL verdict, exit 1.
3. structures file only → exit 1.
4. clean candidate + genqual dir → exit 0 (genqual shapes line
   present).
5. genqual shape collision → "SHAPE candidate … == genqual
   battery shape", exit 1.
6. both candidate dirs + structures → exit 1.
7. no inputs → usage error, exit 2.

## Result

CERT_DIFF DIFFERENTIAL: 7/7 PASS. Compliance at this step:
32 → 31 violations.
