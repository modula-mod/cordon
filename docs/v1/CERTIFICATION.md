# Minimal Intelligence Certification — Protocol (Rung 1)

Status: instrument built and sealed 2026-12-29. **No model has been run
against it.** Thresholds are taken verbatim from
`docs/v1/NEURAL-DIAGNOSIS.md` §"Minimal Intelligence Certification"; this
document is the operational protocol that makes those thresholds testable.
Ladder context: `THE-FRACTION-PLAN.md`, Rung 1.

A model is certified only when it passes all four tests, neural-only,
on a frozen, hash-verified checkpoint, on **three independently sealed
parallel forms**. A model that fails certification is a research result,
not a release.

## The four tests (separately measured, separately passed)

| Test | Instrument | Pass rule |
|---|---|---|
| Memorisation | 200-item probe of the candidate's own trained instances | greedy exact-answer ≥ **95%** |
| Generalisation | Sealed certification form (400 items) | exact-answer ≥ **80%** overall, **no family below 50%**, arithmetic families ≥ **60%** |
| Coherent generation | Measured mechanically over the same form runs | ≥ **95%** of generations terminate by EOS inside budget, **zero** prompt echoes, runaways reported |
| Calibrated abstention | The form's 60 abstention-expected items + all answerable items | abstention recall ≥ **85%**, over-abstention ≤ **5%** |

"Repeatedly" means passing on forms **A, B and C** — disjoint item sets,
same generator discipline, all sealed before the candidate is finalised.
Greedy decoding is deterministic, so re-running one form proves nothing;
repetition only means something across forms.

## The instrument

- Generator: `tools/certification/certgen.py` (version `certgen-1.0.0`).
- Scorer: `tools/certification/certscore.py` — verifies the seal before
  scoring, scores mechanically, and refuses to score a form whose hash
  does not match the manifest.
- Forms: `tools/certification/forms/form-{A,B,C}.jsonl`, 400 items each.
- Manifest + seals: `tools/certification/forms/certification-manifest.json`.

**Seals (committed before any model saw the items):**

| Form | sha256 |
|---|---|
| A | `06ac84435ec0a32c5b79d002f7ca5957fab4220559e54e960adb78f6f1bf506c` |
| B | `6ac76a4263783f75d5199b990f93d9a6e49531eff65a586f97a2b1cebf5d1834` |
| C | `d760602bf827368a7c504f71090071b035b4b957d973fbd7e29f4e39057c0287` |
| Combined | `0f90c1b7178f9e68a8c88dfe0300054170da3c6c1936f0cbbdc6d2edceb31efc` |

The forms are **frozen-eval material** under the same discipline as
evalproto-1: they must never enter any training corpus, curriculum, or
retrieval index, and corpus builders must exclude these files' hashes.
Regenerating a form after a failed run in order to fish for a pass is
forbidden; a new form requires a new generator version and a recorded
reason in this document's amendment log.

## Item design

Interface format is the house eval format, byte-identical to training:
prompt `User: {question}\nAssistant: `, expected = canonical answer.
Refusal string: `I do not know.` (the curriculum's native abstention form).

Composition per form (400): 340 answerable + 60 abstention-expected (15%).

| Family | Answerable | Abstention | Shape |
|---|---|---|---|
| basket_total | 36 | 4 | multi-line basket, quantities × prices, one distractor purchase excluded |
| change_due | 36 | 4 | two purchases, payment by note, change |
| share_split | 36 | 4 | equal split of a total among N people |
| journey_two_step | 36 | 4 | two-leg journey: total / remainder-to-goal / round trip |
| rect_geom | 36 | 4 | rectangle area or perimeter/fence |
| list_stats | 40 | 0 | max / min / range / sum / count-above over a stated list |
| sequence_next | 40 | 0 | arithmetic progression: next term, or the term before the first |
| unit_convert | 40 | 0 | m↔cm, h↔min, dozens, kg↔g, convert-then-combine |
| logic_rank_rules | 40 | 0 | transitive ranking over three people; stated rule → entailment |
| abstention_frames | 0 | 40 | unstated attribute, unintroduced entity, missing operand, unknowable future, other person's unstated fact |

The 20 woven abstention items in the first five families are the *same
surface* with one necessary quantity made indefinite — abstention must
fire inside answerable shapes, not only in a dedicated family.

**Disjointness.** The structures above are deliberately disjoint from the
V1 curriculum's ten template families (`division, remainder, fee,
discount, logic_yes, logic_no, code_add, code_sub, fact_present,
fact_missing`): they exercise the same operations (division inside
share_split, percentages' arithmetic inside baskets and change) inside
problem shapes neither curriculum teaches — multi-step compositions,
distractor quantities, list statistics, sequences, conversions, geometry,
ranking chains. Two scope decisions, recorded: **no code-generation
family** (code-shape generalisation is tracked by the Rung-0 gate sets;
this instrument measures operations, reasoning and abstention) and **no
passage-recall family** (factual recall over sources is Pandora's measured
domain, not the neural certification's).

**Pre-run disjointness gate (mandatory).** Because the V2 curriculum was
still being built when these forms were sealed, disjointness against V2
is enforced procedurally: before the first certification run, the final
V2 curriculum's structure list must be diffed against the `structure`
tags in the three forms (and against the genqual-1/2 battery shapes).
Any structural collision invalidates the affected form; it is replaced
by a new form from a new generator version, re-sealed, and the
replacement recorded here. Skipping this check voids the certification.

Forms are independent of each other: name pools and value bands are
disjoint across A/B/C by construction, and each form has its own seed
(recorded in the manifest).

## Runner contract

Generation is performed by the house eval harness against the **frozen,
hash-verified candidate checkpoint**, with:

- the **neural route only** — tools, Pandora retrieval and memory writes
  disabled; the raw model's completions are what is scored;
- **greedy decoding**, fixed budget of **512 tokens** per item;
- one pass, no retries, no per-item intervention;
- output as JSONL, one record per item:
  `{"id", "output", "eos": bool, "hit_cap": bool}` where `eos` records
  termination by EOS inside budget and `hit_cap` records stopping at the
  token cap.

The checkpoint's manifest hash, the form's seal, and the harness build
are recorded in the run report before scoring begins.

## Scoring rules (certscore.py)

1. **Seal first.** The scorer recomputes the form's sha256 and aborts on
   mismatch with the manifest. An unverifiable form is not scored.
2. **Extraction.** If the output contains `<|answer|>`, the answer is
   the text after its last occurrence; a `<|think|>` with no
   `<|answer|>` counts as no answer emitted. Otherwise the whole output
   is the answer. Comparison is exact after whitespace normalisation
   and stripping one trailing full stop.
3. **Refusal** is an extracted answer containing `I do not know`.
4. **Echo** is an output containing the item's question verbatim or
   beginning with `User:`; **runaway** is `hit_cap` true.
5. **Verdicts** are computed exactly per the table above, per form. The
   scorer prints per-family rates and the full check list; its JSON
   report is committed to `docs/v1/evidence/` with the run record.
6. **Defective items are never dropped.** If the post-run review finds
   an item defective (ambiguous, mis-keyed), it is declared in a defects
   file (`{"id","reason","reviewer"}` per line) and the scorer is re-run
   with `--defects`: the published result carries **both** scorings,
   with and without the defective items. A defect discovered *before* a
   run invalidates and re-seals the form instead (see anti-fishing rule).

## Memorisation probe

The probe is candidate-specific, so it is generated at candidate-freeze
time, not now: `certgen.py probe --from <declared training instances>
--seed <recorded> --count 200` samples 200 of the candidate's own
trained instances and prints the probe's seal, which is recorded in the
run report before generation begins. Pass: exact-answer ≥ 95%
(`certscore.py --probe … --seal …`).

## Gate flow (from the diagnosis, unchanged)

Early-learning gate (Rung 0) → full training authorised → checkpoint
frozen and verified → pre-run disjointness gate → certification on the
frozen checkpoint (probe + forms A/B/C) → only then promotion decisions.
Certification measures model intelligence only; compiler correctness,
runtime performance and training correctness keep their own scoreboards
and are never blended into this verdict.

## Amendment log

- 2026-12-29 — instrument created (`certgen-1.0.0`), forms A/B/C sealed
  (hashes above). No runs performed.
