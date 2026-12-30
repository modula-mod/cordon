# overlap port — differential fixtures and results

Language Programme Phase A, step 4: `tools/corpus-v2/overlap.py`
ported to `tools/corpus-v2/overlap.cor`. The Python original was
removed in the same commit, after the differential passed.

## Fixtures

- Frozen corpora: two short prose passages standing in for the
  heldout/audit texts.
- Synthetic corpus: prose sharing a run of 8-grams with the
  heldout passage, plus two `User: … / Assistant:` blocks.
- Eval sources: (1) a JSON-style file whose `"prompt":` keys do
  NOT match the tool's `prompt: "` extraction pattern (both
  implementations report 0 prompts); (2) a source file with
  three literal `prompt: "…"` entries, one carrying escaped
  quotes — both synthetic questions match exactly.
- An extra plain-text file sharing 13-grams with the audit
  passage.

## Results

- All count lines byte-identical between the implementations in
  both runs (words, distinct/frozen/shared 8-grams, eval
  prompts, synthetic questions, exact matches, 13-gram line,
  OVERLAP CHECK DONE), exit 0 both.
- Shared 8-gram HIT lines identical as sets (4 hits). The Python
  prints hits in set-iteration order, which varies between
  processes; the port prints them sorted — a stated
  presentation-only deviation recorded in the port's header;
  every reported count is identical.

## Result

OVERLAP DIFFERENTIAL: PASS. Compliance at this step:
31 → 30 violations.
