# phrasing_pv fixtures — differential evidence (Language Programme Phase B)

Port: `tools/atomic/phrasing_pv.py` → `tools/atomic/phrasing_pv.cor`
(+ shared `tools/atomic/pv_words.cor`). Build:

```
./build/cordon build runtime/json.cor tools/certification/pyrandom.cor \
  tools/pyfmt.cor tools/ace/ace_shape.cor tools/ace/ace_genlib.cor \
  tools/atomic/pv_words.cor tools/atomic/phrasing_pv.cor -o build/phrasing_pv
```

Differential (script `/tmp/fx45_diff.sh`, run 2026-12-30): for the
default seed (20261229) and seeds 1 and 987654, the Python original
and the port were run as `NAME OUT [SEED]`; the generated TSV, stdout
(including the printed `sha256=` of the written bytes) and exit code
were byte-identical in all 3 runs. Default-seed output sha256:
`e2c8a95ae2bc0546…`. Byte-identical regeneration from the recorded
seed is the sealed-set re-derivation proof for this generator.

Bounded differences: none in output. A missing OUT argument or a
non-integer SEED exits 1 with the port's own stderr message where
Python raises IndexError/ValueError (traceback text is Python's, the
Phase A bounded-difference class); exit codes match.
