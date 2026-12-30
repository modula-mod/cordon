# phrasing_pv2 fixtures — differential evidence (Language Programme Phase B)

Port: `tools/atomic/phrasing_pv2.py` → `tools/atomic/phrasing_pv2.cor`
(+ shared `tools/atomic/pv_words.cor`). Build:

```
./build/cordon build runtime/json.cor tools/certification/pyrandom.cor \
  tools/pyfmt.cor tools/ace/ace_shape.cor tools/ace/ace_genlib.cor \
  tools/atomic/pv_words.cor tools/atomic/phrasing_pv2.cor -o build/phrasing_pv2
```

Differential (script `/tmp/fx45_diff.sh`, run 2026-12-30): for the
default seed (20270101) and seeds 1 and 987654, the Python original
and the port were run as `NAME OUT [SEED]`; the generated TSV, stdout
(including the printed `sha256=` of the written bytes) and exit code
were byte-identical in all 3 runs. Default-seed output sha256:
`90744ed13c557f97…`. Byte-identical regeneration from the recorded
seed is the sealed-set re-derivation proof for this generator.

Bounded differences: none in output; argument-error class as in
phrasing_pv_fixtures.md.
