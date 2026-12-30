# phrasing_forge_pv fixtures — differential evidence (Language Programme Phase B)

Port: `tools/atomic/phrasing_forge_pv.py` → `tools/atomic/phrasing_forge_pv.cor`
(+ shared `tools/atomic/pv_words.cor`). Build:

```
./build/cordon build runtime/json.cor tools/certification/pyrandom.cor \
  tools/pyfmt.cor tools/ace/ace_shape.cor tools/ace/ace_genlib.cor \
  tools/atomic/pv_words.cor tools/atomic/phrasing_forge_pv.cor \
  -o build/phrasing_forge_pv
```

Differential (script `/tmp/fx45_diff.sh`, run 2026-12-30): for the
default seed (20261231) and seeds 1 and 987654, the Python original
and the port were run as `NAME OUT [SEED]`; the generated TSV, stdout
(including the printed `sha256=` of the written bytes) and exit code
were byte-identical in all 3 runs. Default-seed output sha256:
`f6e8a4d29720b1d3…`. Byte-identical regeneration from the recorded
seed is the sealed-set re-derivation proof for this generator. The
port mirrors the original's draw order exactly, including the
`comp(exp, think=None)` case where the think-trace draw happens only
when a think text is present, and the name/thing choice order in the
boxes/word_sent families.

Bounded differences: none in output; argument-error class as in
phrasing_pv_fixtures.md.
