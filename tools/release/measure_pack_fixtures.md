# measure_pack fixtures — differential evidence (Language Programme Phase B)

Port: `tools/release/measure_pack.py` → `tools/release/measure_pack.cor`.
Build:

```
./build/cordon build runtime/json.cor tools/certification/pyrandom.cor \
  tools/pyfmt.cor tools/pyjson.cor tools/ace/ace_shape.cor \
  tools/ace/ace_genlib.cor tools/release/measure_pack.cor \
  -o build/measure_pack
```

Differential (scripts `/tmp/fx13_setup.sh`, `/tmp/fx13_diff.sh`,
stubs `/tmp/fx13_serve.py`, `/tmp/fx13_eval.py`, `/tmp/fx13_ace.py`;
run 2026-12-30). Twin mini-repos: the Python ran **unpatched**,
placed at `<repo>/tools/release/measure_pack.py` so its
`__file__`-derived REPO is the fixture repo; the port ran with
`CORDON_REPO` set to the twin. Both drove stub serve-tool /
v1-eval / ace-model binaries over a fake checkpoint, probe set
and atomic-results dir. The full output trees (measurements.json,
report.md, scoreboard-row.md, quantise/dequantise logs, battery
workspaces incl. the frozen round-trip checkpoint and its
manifest/verified files, probe TSVs, samples) are byte-identical
after masking only the wall-clock artefacts: the `generated`
timestamp, every `seconds` value, RSS figures and the
`/usr/bin/time` logs. The quantise-failure path (stub exits 3)
produces the identical error pack and exit code.

Bounded differences (recorded in the port header): repo root from
CORDON_REPO or the executable's location, where the Python uses
`__file__`; argparse failures print the port's own usage with
exit 2.
