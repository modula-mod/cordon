# Cordon Bleed — prototype (v0)

Claim-by-claim knowledge checking for Cordon answers. Before/within
answering, each checkable claim in a candidate answer is verified against
the verified estate and marked **PROVEN**, **TESTING**, **UNKNOWN** or
**DENIED** — never left unmarked, never PROVEN by default.

Spec: `docs/v1/CORDON-BLEED.md`. Concept:
`CORDON-BLEED-CONCEPT.md` (goal files).

## Files

- `bleed.py` — the checker. Modes: `check` (mark a candidate answer) and
  `precheck` (check the claims an answer intends to use, before the
  answer is formed — only PROVEN claims may serve as premises).
- `eval_cases.json` — the V2 gate's verbatim failure samples (invented
  values `malo` / `D5` / `Reri` / `F8` / `fom`, the fabricated locker
  trace, the wrong atomic arithmetic) plus genuinely provable claims,
  each with gold marks.
- `run_eval.py` — scores the prototype against the gold marks;
  false-PROVEN count reported first. Writes `eval_results.json`.

## Run

```
python3 tools/bleed/run_eval.py
echo '{"answer": "8 * 42 = 328"}' | python3 tools/bleed/bleed.py check -
```

Requires the local Pandora DB service at `127.0.0.1:18773`
(override with `BLEED_PANDORA_URL`). Read-only; no service is touched.
