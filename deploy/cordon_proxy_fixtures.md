# cordon_proxy fixtures — differential evidence (Language Programme Phase C)

Port: `deploy/cordon_proxy.py` → `deploy/cordon_proxy.cor`
(built on `deploy/proxy_common.cor`, `runtime/json.cor`,
`tools/pyjson.cor`, `tools/pyfmt.cor`).
Build:

```
./build/cordon build runtime/json.cor tools/pyfmt.cor \
  tools/pyjson.cor deploy/proxy_common.cor \
  deploy/cordon_proxy.cor -o build/cordon_proxy
```

Differential (script `/tmp/fx_proxy.py`, run 2026-12-30). A
loopback stub app on a fixture port records every raw request
and answers scripted responses (plain page, the login page,
empty response). Both implementations were pointed at the same
fixture files: a launch-key access file, a 33-line training
log (valid TRAIN lines, a TRAIN line missing a field, a
non-TRAIN line), a checkpoint directory (s100 and s150 with
`verified`, s200 without), a unit file whose first
`cordon-one` mention is not the served step, and a score
ledger (three valid rows, then a malformed row, then a row
that must never be reached). Cases: a GET exercising every
header rewrite (Host, Origin, Connection, Accept-Encoding,
Basic Authorization, a custom header); the login-page rewrite;
POST /open key injection (the upstream-received body compared
byte-for-byte); POST without Content-Length; the
training-status document (compared with `generated_at`
masked; structural asserts: latest verified 150, served step
90163, latest scored 131072, trend 3 rows, recent 20 rows,
sustained rate null on first samples) and its cached second
read; a malformed request line and an oversized header block;
an empty upstream response; an upstream-down run (502); and a
POST /open run with the access file missing (silent close, no
upstream request). **PROXY FIXTURES: ALL IDENTICAL.**

Real divergences the differential caught in the port's first
draft, each fixed to match the Python exactly:

- The Python's Host/Origin rewrite values are hardcoded
  literals (`127.0.0.1:18771`), independent of the address it
  connects to; the draft used the connect target.
- The training-status document has no top-level `lr` field
  (it exists only inside the `recent` rows); the draft added
  one.
- A header line without a colon is not an error in the
  Python: `partition(":")` yields the whole line as the name
  and an empty value, and it is forwarded as `Name: `. The
  draft answered 502.

Bounded differences (recorded, not hidden): connections are
handled sequentially (the Python used a thread per
connection); the runtime's sockets carry a fixed 5-second
timeout where the Python used 30 s to connect and 600 s to
read the app (on the loopback estate the app answers or
refuses immediately); a Content-Length written with Python
`int()` quirks (embedded underscores) is rejected as a bad
request where the Python would parse it. Configuration is by
environment for the fixture harnesses (`CORDON_PROXY_*`);
every default is the deployed value, unchanged. The deployed
launcher still starts the deployed Python copy of this proxy —
switching the deployed proxy is a separate governed act, not
part of this port.
