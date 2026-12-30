# pandora_public_proxy fixtures — differential evidence (Language Programme Phase C)

Port: `tools/pandora_public_proxy.py` →
`tools/pandora_public_proxy.cor` (built on
`deploy/proxy_common.cor`, `runtime/json.cor`,
`tools/pyjson.cor`, `tools/pyfmt.cor`).
Build:

```
./build/cordon build runtime/json.cor tools/pyfmt.cor \
  tools/pyjson.cor deploy/proxy_common.cor \
  tools/pandora_public_proxy.cor -o build/pandora_public_proxy
```

Differential (script `/tmp/fx_public.py`, run 2026-12-30). A
loopback stub DB service answers scripted responses (counts
of every type — int, zero, null, float, string — a non-JSON
body, a JSON array body, a stats document carrying the
internal `build` field, an HTTP 500) and records every request
it receives. Cases per implementation: health with and without
X-Forwarded-For; stats (build stripped, state OK); search and
atom happy paths; the state machine (OK / UNKNOWN / raw
fall-through for a string count); limit coercion (string,
over-cap, zero, float, missing, unparseable, boolean);
validation refusals (query too long — the Python measures the
unstripped string — blank, missing; invalid JSON; non-object
JSON; empty body 413; oversized body 413); routing refusals
(404 for unknown paths in both methods and for a POST to a
GET path, 405 for PUT/DELETE/HEAD); an upstream 500 and an
upstream-down run (both 503 UNAVAILABLE with no count field);
a padded query (stripped before forwarding); a non-ASCII
query (the forwarded body is ASCII-escaped exactly as the
Python's json.dumps; the log line carries the raw UTF-8); a
rate-limit run (60 requests pass, the 61st is 429, and a POST
to an unknown path still answers 404 rather than 429 — the
path check precedes the rate check for POST and follows it
for GET). Client responses are byte-identical after
stripping the Python runtime's `Server:`/`Date:` headers;
the stub-recorded upstream requests and the public query log
(with `ts` masked) are byte-identical.
**PUBLIC PROXY FIXTURES: ALL IDENTICAL.**

Bounded differences (recorded, not hidden): the Python
runtime's `Server:` and `Date:` response headers are not
reproduced (the status line, application headers and body
are identical); connections are handled sequentially, one
request per connection (the Python used a threading server
with keep-alive); requests the Python's HTTP layer itself
rejects (a malformed request line, an oversized header
block) get its built-in HTML error pages there and a closed
connection here; upstream redirects are not followed and
chunked upstream responses are not de-chunked (the DB service
frames with Content-Length and never redirects); methods
with no handler in the Python (e.g. TRACE) get the 405 JSON
here instead of its 501 HTML page; non-standard JSON
literals (NaN, Infinity) are rejected here where the Python's
json module accepts them; a Content-Length or string limit
written with Python `int()` quirks (embedded underscores) is
refused/defaulted where the Python would parse it.
Configuration is by environment for the fixture harnesses
(`CORDON_PANDORA_PUBLIC_*`); every default is the deployed
value, unchanged. The deployed proxy still runs its deployed
Python copy — switching it is a separate governed act, not
part of this port.
