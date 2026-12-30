# Rendering fixtures — recorded evidence for the Answer Rendering Engine

Design: `docs/v1/RENDERING-ENGINE.md`. Results:
`docs/v1/RENDERING-ENGINE-RESULTS.md`. Tools:
`tools/rendering/render_lib.cor` (renderer, round-trip parser,
faithfulness audit) and `tools/rendering/rendering.cor` (driver:
`cases | eval | sample | demo | selftest`). The library consumes
`tools/controller/ctrl_lib.cor` unmodified (executor, bundle, Bleed
claim-check, label derivation, router).

Build (compiler built in-clone, `bootstrap/build.sh`, FIXPOINT OK):

```
build/cordon build tools/controller/ctrl_lib.cor \
  tools/rendering/render_lib.cor tools/rendering/rendering.cor \
  -o /root/cordon-diagnosis/runs/engines/build/rendering
```

## Where the evidence lives

Run artefacts: `/root/cordon-diagnosis/runs/engines/` —
`results/cases.log` (generated-case audit), `results/eval-*.tsv`
(per-item sealed-set rows: bare, rendered, via, per-item bare/rendered
correctness, mark), `results/demo.txt` (before/after examples),
`results/sample-pairs.txt` + `results/sample-key.tsv` +
`results/sample-scores.tsv` (the blind fluency sample: pairs, key,
scores — scores recorded and sha-sealed before the key was opened).

## Verification contracts

- `rendering cases` — per operation, generated cases are executed,
  Bleed-checked, rendered, and mechanically audited (value, mark,
  bundle, digest, round-trip parse, re-render determinism). Any
  failure prints by name and the subcommand exits 1.
- `rendering eval SET ITEMS MODE OUT` — on the oracle path the label
  derivation is Stage 1's own (verified 480/480 by Stage 1); the
  router path uses Stage 1's deterministic router. An item whose
  bare form is correct and whose rendered form is not is printed as
  LOST by name; a CONTRADICTED on the system's own execution is
  counted as a defect and never rendered.
- `rendering selftest` — synthetic refusal checks: CONTRADICTED,
  non-PROVEN marks, failed executions and out-of-vocabulary inputs
  are all refused as claims; every NO-CLAIM reason renders an
  auditable, digit-free abstention that yields no parseable claim.
- `rendering sample` — deterministic (LCG seed 501001, the
  controller's constants): regeneration reproduces the identical
  pairs and key.

## Recorded derivations worth naming

- The A/B assignment in the sample alternates strictly (the LCG's
  low bit has period 2 with these constants). Disclosed in the
  results doc as a blindness limitation; the per-answer rubric
  scores are unaffected in substance, but the sample is weaker
  evidence than a properly randomised draw would be.
- The blind sample found one fluency defect the mechanical bars
  cannot see: COMPOSE rendered "1 tens and 7 ones" for a count of
  one. Fixed (singular "ten"/"one" for a count of exactly one) as a
  grammar defect — it changed no rubric score and no mechanical
  result; all mechanical bars were re-run after the fix and are
  identical. The sample was NOT re-scored after the fix.
