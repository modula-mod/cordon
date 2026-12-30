# Certification port — differential fixtures and results

Language Programme Phase A, step 2: `tools/certification/certgen.py`
and `certscore.py` ported to Cordon (`certgen.cor`, `certscore.cor`,
over `pyrandom.cor` — a bit-exact CPython `random.Random`
reimplementation — and `pydumps.cor` — Python `json.dumps` default
separators). The Python originals were removed in the same commit,
after the differentials below passed in full.

## Generator differential

- RNG level: for each certification seed (20261229, 20270314,
  20270601), the first 12 `randint(0, 100)` draws, 6 `choice`
  draws, a 3-of-12 `sample`, and a 200-of-5000 `sample` (the
  selected-set branch) match CPython exactly.
- `certgen generate`: form-A.jsonl, form-B.jsonl, form-C.jsonl and
  certification-manifest.json are **byte-identical** to the Python
  generator's output — and byte-identical to the committed sealed
  forms in `tools/certification/forms/`.
- `certgen probe` (seed 777, 50 items sampled from a recorded
  instances file): byte-identical output, identical seal.

### Re-issuance record (anti-fishing rule)

The sealed forms were re-issued under the Cordon generator as the
programme requires. Because the Cordon generator reproduces the
Python generator's output **byte-for-byte**, the re-issued forms
are the same files: seals A `06ac8443…`, B `6ac76a42…`,
C `d760602b…`, combined `0f90c1b7…` are **unchanged**. No form was
regenerated to hunt a different result; no score in any record
was produced by scoring an old form as if it were new — the forms
are literally identical, which the byte comparison above proves.
The pre-run structure-diff obligation against the final V2
curriculum (CERTIFICATION.md) is unaffected: the forms did not
change.

## Scorer differential

Fixture: a synthetic generations file over form A exercising
exact answers, wrong answers, `<|answer|>` extraction, an
unterminated `<|think|>` trace, question echoes, whitespace /
trailing-dot normalisation, refusals on abstention items,
answered abstention items, EOS and hit-cap mixes.

- Base scoring: stdout and the `--out` JSON report byte-identical.
- With `--defects` (two declared defects): stdout and report
  byte-identical, both scorings carried.
- Probe mode with `--seal`: stdout byte-identical.
- Error paths, stderr and exit code identical: seal mismatch on a
  tampered form file, missing generations, defects referencing
  unknown items.

## Result

CERTIFICATION DIFFERENTIAL: PASS on every case above.
Compliance at this step: 34 → 32 violations.
