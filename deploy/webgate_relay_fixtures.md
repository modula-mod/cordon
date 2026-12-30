# webgate_relay fixtures — differential evidence (Language Programme Phase C)

Port: `deploy/webgate_relay.py` → `deploy/webgate_relay.cor`
(built on `deploy/proxy_common.cor` and
`deploy/unix_relay_common.cor`, shared with the Pandora relay).
Build:

```
./build/cordon build deploy/proxy_common.cor \
  deploy/unix_relay_common.cor deploy/webgate_relay.cor \
  -o build/webgate_relay
```

Differential (script `/tmp/fx_relays.py`, run 2026-12-30; the
same harness and stub-upstream shape as the Pandora relay
fixtures, recorded in `deploy/pandora_relay_fixtures.md`). The
Python original ran unpatched with only its `UPSTREAM` and
`SOCK_PATH` module constants pointed at the fixture by the
driver, and the port ran with
`CORDON_WEBGATE_RELAY_UPSTREAM_PORT` set to the same fixture
port. Nine cases: the three allowed endpoints forwarded
(POST /v1/fetch, POST /v1/query, GET /health), a denied path
and a denied method (403), an empty-upstream 502, a malformed
request line, an invalid Content-Length and an oversized
Content-Length (both close with no response) — plus a separate
upstream-down run (connect refused → 502). Client responses
are byte-identical, the stub-recorded upstream raw requests
are byte-identical, and the stderr DENIED / UNAVAILABLE
decision lines are identical: **RELAY FIXTURES: ALL IDENTICAL**.

Bounded differences (recorded, not hidden): connections are
handled sequentially (the Python original used a thread per
connection; the wire behaviour is the same); the upstream port
can be overridden by environment for fixtures (the deployed
default is 18775, unchanged); the socket's 5-second
send/receive timeouts come from the runtime's `net_*` builtins.
The deployed launcher still starts the deployed Python copy of
this relay — switching the deployed relay is a separate
governed act, not part of this port.
