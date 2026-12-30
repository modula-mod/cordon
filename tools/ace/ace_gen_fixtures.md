# ace_gen port — differential fixtures (Language Programme Phase B)

Port: `tools/ace/ace_gen.cor` (+ shared `tools/ace/ace_genlib.cor`),
from `tools/ace/ace_gen.py`. Randomness is CPython's MT19937 via
`tools/certification/pyrandom.cor` (extended additively with
`pr_random_f64`, CPython `random()`), so generated files are
byte-identical from the same seed.

Method: each case ran the Python original and the port into twin
directories with identical relative arguments; stdout, stderr,
exit code and every produced file were compared byte-for-byte
(`diff -r` clean unless noted).

| Case | Result |
| --- | --- |
| `probe --seed 4242` (default per-level 8; 320 items) | TSV, stdout, stderr, exit 0 identical |
| `probe --seed 777 --per-level 4` | identical (whole twin dirs) |
| `probe --seed 99 --per-level 3 --exclude <seed-4242 probe>` | identical |
| `mix --plan plan.json --total 200 --seed 777` (plan produced by ace_profile.py from a synthetic scores TSV covering edges 0/1/2/5 and unmeasured levels) | identical |
| `mix --total 37 --seed 5 --exclude <mix out>` | identical |
| `verify` on a clean 200-item mix | `verified 200 items, 0 bad`, exit 0, identical |
| `verify` on a corrupted TSV (wrong expected, bare mismatch, corrupted equation) | the same 3 FAIL lines with the Python's reason strings, `verified 4 items, 3 bad`, exit 1, identical |

Divergence class (Phase A pattern, bounded and stated):
argparse usage/error text is the port's own (exit code 2
preserved); flags take the space form only (`--seed 5`, not
`--seed=5`); a TSV that fails the loader's assertions aborts
with the port's message and exit 1 where Python prints an
AssertionError traceback (exit 1); a plan whose family entry
lacks `edge`/`level_shares` is not diagnosed (Python raises
KeyError) — plans are produced by ace_profile, which always
emits both.

The differential caught, during the port, two classes of error
in an early draft built from the design notes rather than the
source: wrong operand ranges/question text in the add,
subtract, multiply and compose generators, and wrong
`cmpm`/`cmpa` closed forms. The shipped port follows the source
exactly; the fixtures above are the proof.
