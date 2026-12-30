# bleed fixtures — differential evidence (Language Programme Phase B)

Port: `tools/bleed/bleed.py` → `tools/bleed/bleed.cor` +
`tools/bleed/bleed_lib.cor`. Build:

```
./build/cordon build runtime/json.cor tools/certification/pyrandom.cor \
  tools/pyfmt.cor tools/pyjson.cor tools/ace/ace_shape.cor \
  tools/ace/ace_genlib.cor tools/bleed/bleed_lib.cor \
  tools/bleed/bleed.cor -o build/bleed
```

Differential (driver `/tmp/fx10_diff.py`, fixture Pandora stub
`/tmp/fx10_stub.py` serving recorded Webster-1913-style atoms on
127.0.0.1:18799; run 2026-12-30; the live Pandora was never
queried). Compared byte-for-byte (stdout, stderr, exit codes) with
only `checked_at` and `bundle_id` masked — the one enumerated
nondeterminism, inherent to the Python as well:

- every case of the committed `eval_cases.json` (19 cases) and
  `eval_unfamiliar.json` (54 cases) in check and precheck modes;
- a denied-source definitional claim (DENIED);
- **reproduce** over the 49 PROVEN bundles emitted by the Python's
  own runs — the port re-derives every verdict from the Python's
  preserved evidence, including recomputing each bundle hash;
- both corruption shapes from run_eval (stale hash; tampered then
  rehashed with the Python's own bundle_hash) — both caught
  identically;
- the checker-outage case over stdin (`check -`, dead Pandora
  port): TESTING / UNAVAILABLE, never PROVEN;
- the usage path (no arguments): the module docstring printed
  verbatim, exit 2.

Result: ALL IDENTICAL. The regexes are re-implemented as byte-wise
scanners with the same leftmost non-overlapping semantics
(documented in the port header); malformed-bundle reproduction
reports "bundle malformed: '<key>'" where Python formats its
KeyError identically for missing keys.
