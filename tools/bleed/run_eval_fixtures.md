# run_eval fixtures — differential evidence (Language Programme Phase B)

Port: `tools/bleed/run_eval.py` → `tools/bleed/run_eval.cor`
(checker in-process via bleed_lib; outage + reproduction phases
shell to the built bleed binary via BLEED_BIN, as the Python
shells to bleed.py). Build:

```
./build/cordon build runtime/json.cor tools/certification/pyrandom.cor \
  tools/pyfmt.cor tools/pyjson.cor tools/ace/ace_shape.cor \
  tools/ace/ace_genlib.cor tools/bleed/bleed_lib.cor \
  tools/bleed/run_eval.cor -o build/run_eval
```

Differential (script `/tmp/fx12_diff.sh`, fixture Pandora stub
`/tmp/fx10_stub.py`; run 2026-12-30): the Python ran from a
self-contained fixture copy (original bleed.py + run_eval.py +
both eval sets); the port ran against a twin directory. stdout,
stderr, exit codes and the results JSONs are byte-identical with
only `bundle_id` / `checked_at` masked, for both committed sets:

- `eval_cases.json` — marking accuracy **33/33 (1.0)**, exit 0;
- `eval_unfamiliar.json` — marking accuracy **62/62 (1.0)**, exit 0;

with zero false-PROVEN, the outage case OK, every genuine bundle
reproduced, and both corrupted bundles (stale hash, rehashed)
caught — identically on both implementations.

Bounded differences (recorded in the port header): paths resolve
against BLEED_DIR where the Python resolves against its own
directory; in the stdout listing of a claim-count error entry,
Python's repr prints the "got" tuples with parentheses where the
port prints JSON-style brackets (the results JSON is identical;
no count errors occur on the committed sets).
