# oasis_claims fixtures — differential evidence (Language Programme Phase D)

Port: `tools/oasis_claims.py` → `tools/oasis_claims.cor`
(built on `runtime/json.cor`, `tools/pyfmt.cor`, `tools/pyjson.cor` —
`pj_dumps` in its Python-default separators mode for the JSONL
outputs and its indent-1 / ensure_ascii mode for the manifest).
Build:

```
./build/cordon build runtime/json.cor tools/pyfmt.cor \
  tools/pyjson.cor tools/oasis_claims.cor -o build/oasis_claims
```

Differential (harness in `/tmp/fxoc_*` on the VPS, run
2026-12-30; scratch only — neither implementation ever touched
the live Pandora data or the live Oasis tree). The Python
original hardcodes its three paths as module constants with no
override, so the harness ran a COPY of the original
(`/tmp/fxoc_py/orig.py`) patched by sed in exactly three
places, all path constants, no logic:

```
DATA  = "/srv/pandora-db/data"              -> "<tree>/data"
ATOMS = "/srv/pandora-db/staging/atoms.txt" -> "<tree>/atoms.txt"
OASIS = "/srv/pandora-oasis"                -> "<tree>/oasis"
```

(verified by diffing the copy against the original: 3 changed
lines; `STATE` derives from `OASIS` in the original and follows
automatically). The port ran with `CORDON_OASIS_CLAIMS_DATA`,
`CORDON_OASIS_CLAIMS_ATOMS` and `CORDON_OASIS_CLAIMS_OASIS`
set to the same scratch tree; its defaults are the original
values, unchanged. Both implementations ran against identical
synthetic trees (3 sources, 7 chunks with byte-offset
chunkmeta, 7 Webster-style atoms) exercising: EVENT-YEAR
claims before and after the verb, the `in the year` form,
`b. YYYY`, B.C. years in both atom and chunk text (values in
the `-YYYY` namespace), POPULATION by digits with grouping
(`12,500`), by population-of phrasing, and by number words —
including the number-word grammar's own edge that a token may
not END in `thousand`/`million`, so "population was thirty
thousand inhabitants" yields `inhabitants = 30` from the
population-of pattern in BOTH implementations — MEASURE
claims under the first-dimension-noun rule (one sentence
yielding both `height-feet` and `height-miles`), the
page/figure/chapter stripping exclusions (`p. 45`, `fig. 3`,
`no. 7`, `chap. 9`, `pp. 112` produce no claims), the
ambiguity guard (a sentence mentioning Alpha and Beta yields
no claim from either), the modifier guard ("The Alpha Rotella
was founded in 1200" yields no Alpha claim), the unit-word
subject exclusion (`mile` carries an atom claim but is never
a chunk-claim candidate), agreed attributes recorded beside
contested ones, and first-run preservation of the v0 outputs
(the trees were seeded with sentinel `reconciliations.jsonl`,
`recon_pairs.tsv` and `concept_recon.tsv`).

Run 1 (no arguments): stdout byte-identical, exit 0 both, and
ALL files under the Oasis tree byte-identical — claims.jsonl,
reconciliations.jsonl, concept_recon.tsv, recon_pairs.tsv,
claims_manifest.json, recon-v1-sample.jsonl and the three
preserved *-v0 files (20 claims, 4 reconciliation records).
Run 2 (`--sample 2`, fresh trees): stdout and the whole tree
byte-identical again, the sample stepping to 2 records.
**OASIS CLAIMS FIXTURES: ALL IDENTICAL.**

Bounded substitutions (also stated in the port header, never
silent): the live paths are taken from the environment with
the original values as defaults (Phase C relay precedent);
the hand-check sample print line keeps the Python's hardcoded
literal `/srv/pandora-oasis/recon-v1-sample.jsonl` text,
exactly as the original prints it, while the file itself is
written under the configured OASIS. There is no regex engine
in Cordon: every pattern is hand-coded with the regex's own
backtracking order (the fixtures are the proof); case-insensitive
patterns match on an ASCII-lowered copy at identical byte
positions, and BD_RE — case-sensitive in the Python — is
matched on the original text. `\d`, `\s` and word characters
are the ASCII sets (Python's are Unicode-aware; the corpus is
pre-1923 English and the fixtures are ASCII); string slices,
`[:280]` excerpts and chunk offset/length slicing are
byte-based (Python counts code points; the chunkmeta offsets
are byte offsets into the UTF-8 blob and coincide on ASCII
text).

Set-iteration audit (required by the porting discipline):
every Python set in the original feeds only `len()` checks,
membership tests or `sorted()` output — `vals`/`srcset` in
reconciliation, `pairs`, `by_concept` values, `atom_claim_subjects`,
`seen` in extract's dedup (first-occurrence order is kept by
the accompanying list) — EXCEPT the mention-form set in
`mention_pat`, whose alternatives differ only at hyphen/space
positions, so at most one form can match at any position
whatever the alternation order; the port uses the fixed order
(concept, hyphens→spaces, spaces→hyphens). No output's line
order depends on set iteration, so the outputs above are
compared byte-for-byte with NO order normalisation and no
bounded substitution was needed on this point. The deployed
Pandora/Oasis live trees were not touched by this port or its
fixtures.
