#!/usr/bin/env python3
# Web gateway relay for the Cordon One preview (infra glue, not part
# of the app). Mirrors deploy/pandora_relay.py exactly in shape.
#
# The preview worker runs inside a loopback-only network namespace
# (one/v1/server.cor "worker" mode), so it cannot reach the Cordon
# Web Gateway service on the host's 127.0.0.1:18775. A socat bridge
# inside the namespace listens on 127.0.0.1:18775 there and forwards
# over a private unix socket to this relay on the host; this relay is
# the only part that talks to the real service. Same shape as the
# preview's own 18771 relay, in reverse.
#
# READ-ONLY, NARROWLY SCOPED — this relay:
# - forwards ONLY the gateway endpoints the preview uses, verbatim:
#     POST /v1/fetch, POST /v1/query, GET /health
#   to the gateway at 127.0.0.1:18775 — the only host address it can
#   reach at all. Nothing else on the host is reachable through it.
#   (The gateway itself enforces the allowlist, kill switch, rate
#   limit, budget and SSRF guard; this relay adds endpoint scoping
#   on the namespace boundary, it does not replace gateway policy.)
# - refuses any other method/path with HTTP 403, logged as a policy
#   DENIED at the relay, so a refusal never masquerades as a
#   knowledge state (Four-States Doctrine).
# - answers 502 when the service is unreachable, which the client
#   reports as UNAVAILABLE — never as an UNKNOWN.
# - adds no public surface: it listens on a unix socket inside the
#   preview's private directory (mode 0600); the service stays bound
#   to host loopback only.
#
# Usage: webgate_relay.py <unix-socket-path>
# Started and stopped by the launcher's relay mode (one/v1/server.cor).
# Requests are logged to stderr (method + path + decision only, no
# bodies).
import os, socket, sys, threading

SOCK_PATH = sys.argv[1] if len(sys.argv) > 1 else "checkpoints/v1/private/web.sock"
UPSTREAM = ("127.0.0.1", 18775)
ALLOWED = {("POST", "/v1/fetch"), ("POST", "/v1/query"), ("GET", "/health")}
MAX_HEAD = 65536
MAX_BODY = 1024 * 1024
MAX_RESP = 16 * 1024 * 1024

def log(msg):
    print("webgate-relay: %s" % msg, file=sys.stderr, flush=True)

def read_request(conn):
    data = b""
    while b"\r\n\r\n" not in data:
        chunk = conn.recv(65536)
        if not chunk:
            return None
        data += chunk
        if len(data) > MAX_HEAD:
            return None
    head, rest = data.split(b"\r\n\r\n", 1)
    lines = head.decode("latin-1").split("\r\n")
    parts = lines[0].split(" ")
    if len(parts) != 3:
        return None
    method, path = parts[0], parts[1]
    clen = 0
    for ln in lines[1:]:
        k, _, v = ln.partition(":")
        if k.strip().lower() == "content-length":
            try:
                clen = int(v.strip() or "0")
            except ValueError:
                return None
    if clen < 0 or clen > MAX_BODY:
        return None
    body = rest
    while len(body) < clen:
        chunk = conn.recv(65536)
        if not chunk:
            break
        body += chunk
    return method, path, head + b"\r\n\r\n" + body[:clen]

def reply_error(conn, code, text):
    payload = ("{\"error\":\"%s\"}" % text).encode()
    resp = ("HTTP/1.1 %s\r\nContent-Type: application/json\r\nContent-Length: %d\r\nConnection: close\r\n\r\n"
            % (code, len(payload))).encode() + payload
    try:
        conn.sendall(resp)
    except Exception:
        pass

def handle(conn):
    try:
        req = read_request(conn)
        if req is None:
            conn.close()
            return
        method, path, raw = req
        if (method, path) not in ALLOWED:
            log("DENIED %s %s (not a web gateway endpoint)" % (method, path))
            reply_error(conn, "403 Forbidden", "webgate relay: endpoint not allowed")
            return
        try:
            up = socket.create_connection(UPSTREAM, timeout=5)
        except Exception:
            log("UNAVAILABLE upstream connect failed for %s %s" % (method, path))
            reply_error(conn, "502 Bad Gateway", "webgate relay: service unavailable")
            return
        try:
            up.settimeout(30)
            up.sendall(raw)
            resp = b""
            while len(resp) <= MAX_RESP:
                chunk = up.recv(65536)
                if not chunk:
                    break
                resp += chunk
        finally:
            up.close()
        if resp:
            conn.sendall(resp)
        else:
            log("UNAVAILABLE empty upstream response for %s %s" % (method, path))
            reply_error(conn, "502 Bad Gateway", "webgate relay: empty upstream response")
    except Exception as e:
        print("webgate-relay error: %s" % type(e).__name__, file=sys.stderr, flush=True)
    finally:
        try:
            conn.close()
        except Exception:
            pass

def main():
    try:
        os.unlink(SOCK_PATH)
    except FileNotFoundError:
        pass
    old = os.umask(0o077)
    srv = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
    srv.bind(SOCK_PATH)
    os.umask(old)
    try:
        os.chmod(SOCK_PATH, 0o600)
    except Exception:
        pass
    srv.listen(64)
    log("listening on %s -> %s:%d (allowlist: POST /v1/fetch, POST /v1/query, GET /health)"
        % (SOCK_PATH, UPSTREAM[0], UPSTREAM[1]))
    while True:
        c, _ = srv.accept()
        threading.Thread(target=handle, args=(c,), daemon=True).start()

if __name__ == "__main__":
    main()
