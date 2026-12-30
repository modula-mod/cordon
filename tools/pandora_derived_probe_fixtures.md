# pandora_derived_probe fixtures — differential evidence (Language Programme Phase D)

Port: `tools/pandora_derived_probe.py` → `tools/pandora_derived_probe.cor`
(built on `runtime/json.cor`, `tools/pyfmt.cor`, `tools/pyjson.cor` —
`pj_escape_ascii` for the request bodies).
Build:

```
./build/cordon build runtime/json.cor tools/pyfmt.cor \
  tools/pyjson.cor tools/pandora_derived_probe.cor \
  -o build/pandora_derived_probe
```

Differential (harness in `/tmp/fxdp1` on the VPS, run 2026-12-30;
scratch only — neither implementation ever touched the live
service or live data). The Python original hardcodes the API
base and the two data paths with no override, so the harness
ran a COPY of the original (`/tmp/fxdp1/orig.py`) patched by
sed in exactly three places, all path constants, no logic:

```
http://127.0.0.1:18773            -> http://127.0.0.1:18931   (run 1) / :18937 (run 2, API down)
/srv/pandora-db/data/chunks.txt   -> /tmp/fxdp1/chunks.txt
/srv/pandora-db/data/index.txt    -> /tmp/fxdp1/index.txt
```

(verified by diffing the copy against the original: 3 changed
lines). The port ran with `CORDON_DERIVED_PROBE_API_PORT`,
`CORDON_DERIVED_PROBE_CHUNKS` and `CORDON_DERIVED_PROBE_INDEX`
set to the same scratch values; its defaults are the original
values, unchanged.

Fixtures: a stub HTTP server on the scratch loopback port
serving scripted `/v1/atom` and `/v1/search` responses keyed by
the exact request body (a body answered with a sequence of
responses where a pass must be distinguished, e.g. `zebras`:
count 0 on pass 1, a hit on the identical pass-2 query), and
small synthetic `chunks.txt` / `index.txt` / `artefacts.jsonl`
files. 17 probes covering: the atom definition path (three of
the five fullmatch patterns, plus `define` with a stopword-only
target), search passes 1, 2 (first-two-terms and
single-longest fallbacks) and 3, a duplicate pass-2 query, an
HTTP 500 (→ `{}`), a malformed JSON body (→ `{}`), abstention
kept and abstention broken by the derived index, a derived
flip via a source chunk, the source guard on a derived match,
hyphenated and apostrophised terms (`red-breast`, trailing-`s`
stripping in term matching), the discriminative-term boundary
(df 1023 admitted, df 1024 and 2000 not), a chunk header
preamble line, and malformed index lines (4-field `TERM`,
non-`TERM`, no pipes). Run 1 (stub up): stdout byte-identical,
exit 0 both, and the stub-recorded request logs (method, path
and body of all 32 requests) byte-identical. Run 2 (API down,
connection refused on every call): stdout byte-identical, exit
0 both. **DERIVED PROBE FIXTURES: ALL IDENTICAL.**

Bounded substitutions (also stated in the port header, never
silent): the live paths are taken from the environment with
the original values as defaults (Phase C relay precedent);
the HTTP header set is the raw `net_*` request (Host,
Content-Type, Content-Length, Connection: close), not
urllib's — the recorded request BODIES are identical, the
headers are not compared; case folding is ASCII (Python
`str.lower` also folds a few exotic Unicode code points into
`[a-z]`; the patterns match ASCII classes only, so the
difference is confined to inputs whose lowering crosses the
ASCII boundary, e.g. the Kelvin sign); whitespace is the
ASCII set; string slices/lengths are byte-based (Python
counts code points; fixture texts are ASCII); `\d` in the
hand-coded patterns is `[0-9]` (Python `\d` also matches
Unicode decimal digits); a non-object JSON body from the API
raises in the Python (AttributeError on `.get`, nonzero exit)
and is treated as `{}` (no evidence) by the port — malformed
JSON is `{}` in both. The deployed probe's live service and
data were not touched by this port or its fixtures.
