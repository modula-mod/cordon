# pandora_relay fixtures — differential evidence (Language Programme Phase C)

Port: `deploy/pandora_relay.py` → `deploy/pandora_relay.cor`
(built on `deploy/proxy_common.cor` and
`deploy/unix_relay_common.cor`, shared with the webgate relay).
Build:

```
./build/cordon build deploy/proxy_common.cor \
  deploy/unix_relay_common.cor deploy/pandora_relay.cor \
  -o build/pandora_relay
```

Runtime features built for this phase, with suite proofs in
`tests/net_runtime_proofs.cor`: `net_listen_unix` /
`net_connect_unix` (socket created under umask 0077, chmod 0600),
`net_peer_name`, `now_epoch_ms` (wall clock; `now_ms` stays
monotonic).

Differential (script `/tmp/fx_relays.py`, run 2026-12-30). A
loopback stub upstream on a fixture port records every raw
request and answers canned responses; the Python original ran
unpatched with only its `UPSTREAM` and `SOCK_PATH` module
constants pointed at the fixture by the driver, and the port
ran with `CORDON_PANDORA_RELAY_UPSTREAM_PORT` set to the same
fixture port. Nine cases per relay: the three allowed endpoints
forwarded (POST /v1/search, POST /v1/atom, GET /health), a
denied path and a denied method (403), an empty-upstream 502, a
malformed request line, an invalid Content-Length and an
oversized Content-Length (both close with no response) — plus a
separate upstream-down run (connect refused → 502). Client
responses are byte-identical, the stub-recorded upstream raw
requests are byte-identical, and the stderr DENIED / UNAVAILABLE
decision lines are identical: **RELAY FIXTURES: ALL IDENTICAL**.

Bounded differences (recorded, not hidden): connections are
handled sequentially (the Python original used a thread per
connection; the wire behaviour is the same); the upstream port
can be overridden by environment for fixtures (the deployed
default is 18773, unchanged); the socket's 5-second send/receive
timeouts come from the runtime's `net_*` builtins. The deployed
launcher still starts the deployed Python copy of this relay —
switching the deployed relay is a separate governed act, not
part of this port.
