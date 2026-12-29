# Cordon Bleed — prototype (v1)

Claim-by-claim knowledge checking for Cordon answers. Before/within
answering, each checkable claim in a candidate answer is verified
against the verified estate and marked **PROVEN**, **TESTING**,
**CONTRADICTED**, **UNKNOWN** or **DENIED** — never left unmarked,
never PROVEN by default. CONTRADICTED is a distinct verdict (the
estate affirmatively states otherwise; its true value travels with
the mark), not a flavour of TESTING.

Every PROVEN claim carries a **reproduction bundle**: the preserved
evidence (atom ids + meaning hashes, the record text + its hash, or
the execution operands/result), checker identity/version and a
timestamp, sealed by a bundle hash. A PROVEN whose evidence cannot be
independently reproduced does not stand.

Spec: `docs/v1/CORDON-BLEED.md`. Concept:
`CORDON-BLEED-CONCEPT.md` (goal files).

## Files

- `bleed.py` — the checker. Modes: `check` (mark a candidate answer),
  `precheck` (check the claims an answer intends to use, before the
  answer is formed — only PROVEN claims may serve as premises) and
  `reproduce` (re-derive every PROVEN verdict in a file from its
  preserved bundle; exit 1 on any divergence).
- `eval_cases.json` — the foundation set: the V2 gate's verbatim
  failure samples (invented values `malo` / `D5` / `Reri` / `F8` /
  `fom`, the fabricated locker trace, the wrong atomic arithmetic)
  plus genuinely provable claims, each with gold marks.
  `eval_results.json` — its latest scored run.
- `gen_unfamiliar.py` — generates `eval_unfamiliar.json`, the v1
  out-of-sample set: 62 claims the foundation set never touched
  (fresh entities, values, definitions, arithmetic shapes; near-miss
  contradictions; estate-silent truths), gold-labelled from
  construction, never from checker output.
  `eval_unfamiliar_results.json` — its scored run.
- `run_eval.py [cases.json] [results.json]` — scores a set against
  its gold marks (false-PROVEN reported first), runs the
  checker-outage case, and runs the reproduction phase: all genuine
  bundles must reproduce, and two deliberately corrupted bundles
  (stale hash; rehashed after tampering) must both be caught.

## Run

```
python3 tools/bleed/run_eval.py
python3 tools/bleed/run_eval.py eval_unfamiliar.json eval_unfamiliar_results.json
echo '{"answer": "8 * 42 = 328"}' | python3 tools/bleed/bleed.py check -
```

Requires the local Pandora DB service at `127.0.0.1:18773`
(override with `BLEED_PANDORA_URL`). Read-only; no service is touched.
