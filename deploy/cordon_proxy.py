#!/usr/bin/env python3
# Cordon One preview proxy (infra glue, not part of the app).
# Listens on 127.0.0.1:18772, forwards to the app relay on 127.0.0.1:18771.
# - Rewrites Host to 127.0.0.1:18771 and Origin to http://127.0.0.1:18771
#   (the app only accepts those local values by design).
# - POST /open: replaces the form 'key' field with the app's current launch
#   key read fresh from the private access file, so the browser user only
#   needs the outer nginx Basic Auth + a conversation name.
# - Login page: replaces the visible key input with a hidden field (the real
#   key is injected server-side on submit) and adjusts the hint sentence.
# - GET /training-status.json: live training panel data (infra glue). Reads
#   the trainer log + checkpoint store READ-ONLY and the score ledger TSV.
#   Sustained tok/s is computed from token deltas over a measured wall-clock
#   window between proxy samples (>=20s apart); the log's own tok_s field is
#   a cumulative lineage average and is NOT used. Result cached 5 seconds.
# The launch key is never logged and never sent to the browser.
import json, os, re, socket, threading, time, sys
from urllib.parse import parse_qsl, urlencode

LISTEN = ("127.0.0.1", 18772)
UPSTREAM = ("127.0.0.1", 18771)
ACCESS_FILE = "/srv/cordon-one/checkpoints/v1/private/access"
TRAIN_LOG = "/workspace/cordon-one-v1-evidence/training.log"
CKPT_DIR = "/workspace/cordon-one-v1/checkpoints/v1"
LEDGER_TSV = "/srv/cordon-one/docs/v1/evidence/scores-ledger.tsv"
UNIT_FILE = "/etc/systemd/system/cordon-one.service"
TARGET_STEP = 131072
MAX_REQ = 2 * 1024 * 1024
MAX_RESP = 16 * 1024 * 1024

def read_key():
    with open(ACCESS_FILE, "r") as f:
        return f.read().strip()

_cache = {"t": 0.0, "data": None}
_samples = []  # (wall_time, tokens, step)
_lock = threading.Lock()

def _train_lines(n=25):
    try:
        with open(TRAIN_LOG, "rb") as f:
            f.seek(0, os.SEEK_END)
            size = f.tell()
            f.seek(max(0, size - 65536))
            text = f.read().decode("utf-8", "replace")
    except Exception:
        return []
    out = []
    for ln in text.splitlines():
        if not ln.startswith("TRAIN "):
            continue
        d = {}
        for kv in ln[6:].split():
            if "=" in kv:
                k, v = kv.split("=", 1)
                d[k] = v
        try:
            out.append({"step": int(d["step"]), "tokens": int(d["tokens"]),
                        "loss": float(d["loss"]), "lr": float(d["lr"])})
        except Exception:
            pass
    return out[-n:]

def _latest_verified():
    best = None
    try:
        for name in os.listdir(CKPT_DIR):
            m = re.fullmatch(r"s(\d+)", name)
            if m and os.path.exists(os.path.join(CKPT_DIR, name, "verified")):
                s = int(m.group(1))
                if best is None or s > best:
                    best = s
    except Exception:
        pass
    return best

def _served_step():
    try:
        with open(UNIT_FILE) as f:
            m = re.search(r"cordon-one\s+(\d+)", f.read())
            return int(m.group(1)) if m else None
    except Exception:
        return None

def _ledger():
    rows = []
    try:
        with open(LEDGER_TSV) as f:
            for ln in f:
                ln = ln.rstrip("\n")
                if not ln or ln.startswith("#") or ln.startswith("step\t"):
                    continue
                p = ln.split("\t")
                if len(p) >= 6:
                    rows.append({"step": int(p[0]), "neural": int(p[1]),
                                 "neural_think": int(p[2]), "tool_assisted": int(p[3]),
                                 "model01_ref": int(p[4]), "model_sha256": p[5]})
    except Exception:
        pass
    return rows

def training_status():
    now = time.time()
    with _lock:
        if _cache["data"] is not None and now - _cache["t"] < 5.0:
            return _cache["data"]
        lines = _train_lines(25)
        cur = lines[-1] if lines else None
        if cur:
            if not _samples or now - _samples[-1][0] >= 20.0:
                _samples.append((now, cur["tokens"], cur["step"]))
                del _samples[:-6]
        rate = None
        eta = None
        if cur and len(_samples) >= 2:
            t0, tok0, st0 = _samples[0]
            t1, tok1, st1 = _samples[-1]
            if t1 > t0 and tok1 > tok0:
                rate = (tok1 - tok0) / (t1 - t0)
                if rate > 0:
                    tps = (tok1 - tok0) / float(st1 - st0) if st1 > st0 else 0
                    if tps > 0:
                        eta = (TARGET_STEP - cur["step"]) * tps / rate
        rows = _ledger()
        served = _served_step()
        data = {
            "in_progress": True,
            "target_step": TARGET_STEP,
            "step": cur["step"] if cur else None,
            "tokens": cur["tokens"] if cur else None,
            "loss": cur["loss"] if cur else None,
            "sustained_tok_s": rate,
            "eta_seconds": eta,
            "recent": lines[-20:],
            "latest_verified_checkpoint": _latest_verified(),
            "served_step": served,
            "latest_scored": rows[-1] if rows else None,
            "trend": rows[-5:],
            "served_scores": next((r for r in rows if r["step"] == served), None),
            "generated_at": int(now),
        }
        _cache["t"] = now
        _cache["data"] = data
        return data

def read_request(conn):
    data = b""
    while b"\r\n\r\n" not in data:
        chunk = conn.recv(65536)
        if not chunk:
            return None
        data += chunk
        if len(data) > 65536:
            return None
    head, rest = data.split(b"\r\n\r\n", 1)
    lines = head.decode("latin-1").split("\r\n")
    method, path, version = lines[0].split(" ", 2)
    headers = []
    clen = 0
    for ln in lines[1:]:
        k, _, v = ln.partition(":")
        headers.append((k.strip(), v.strip()))
        if k.strip().lower() == "content-length":
            clen = int(v.strip() or "0")
    body = rest
    while len(body) < clen:
        chunk = conn.recv(65536)
        if not chunk:
            break
        body += chunk
    return method, path, headers, body[:clen]

def handle(conn):
    try:
        req = read_request(conn)
        if req is None:
            conn.close(); return
        method, path, headers, body = req
        if method == "GET" and path == "/training-status.json":
            payload = json.dumps(training_status()).encode()
            resp = b"HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nCache-Control: no-store\r\nContent-Length: " + str(len(payload)).encode() + b"\r\nConnection: close\r\n\r\n" + payload
            conn.sendall(resp)
            return
        if method == "POST" and path == "/open":
            try:
                pairs = parse_qsl(body.decode("utf-8", "replace"), keep_blank_values=True)
                pairs = [(k, v) for (k, v) in pairs if k != "key"]
                pairs.append(("key", read_key()))
                body = urlencode(pairs).encode()
            except Exception as e:
                print("open-inject failed: %s" % type(e).__name__, file=sys.stderr, flush=True)
                conn.close(); return
        out = []
        seen_len = False
        for k, v in headers:
            lk = k.lower()
            if lk == "host":
                out.append(("Host", "127.0.0.1:18771"))
            elif lk == "origin":
                out.append(("Origin", "http://127.0.0.1:18771"))
            elif lk == "connection":
                continue
            elif lk == "content-length":
                out.append(("Content-Length", str(len(body)))); seen_len = True
            elif lk == "accept-encoding":
                continue
            elif lk == "authorization" and v.lower().startswith("basic "):
                continue
            else:
                out.append((k, v))
        if not seen_len and (method == "POST" or len(body) > 0):
            out.append(("Content-Length", str(len(body))))
        out.append(("Connection", "close"))
        req_bytes = ("%s %s HTTP/1.1\r\n" % (method, path)).encode() + \
            b"".join(("%s: %s\r\n" % (k, v)).encode("latin-1") for k, v in out) + b"\r\n" + body
        up = socket.create_connection(UPSTREAM, timeout=30)
        up.settimeout(600)
        up.sendall(req_bytes)
        resp = b""
        while len(resp) <= MAX_RESP:
            chunk = up.recv(65536)
            if not chunk:
                break
            resp += chunk
        up.close()
        if b"\r\n\r\n" in resp:
            rhead, rbody = resp.split(b"\r\n\r\n", 1)
            if b"name='key'" in rbody:
                rbody = rbody.replace(
                    b"<label>Local access key<input name='key' type='password' autocomplete='current-password' required></label>",
                    b"<input name='key' type='hidden' value='proxy'>")
                rbody = rbody.replace(
                    b"Use the key shown at launch. Open an existing conversation by its name or enter a new name to start one.",
                    b"Authenticated preview. Open an existing conversation by its name or enter a new name to start one.")
                rlines = [ln for ln in rhead.split(b"\r\n") if not ln.lower().startswith(b"content-length:")]
                rhead = b"\r\n".join(rlines) + ("\r\nContent-Length: %d" % len(rbody)).encode()
                resp = rhead + b"\r\n\r\n" + rbody
        conn.sendall(resp)
    except Exception as e:
        print("proxy error: %s" % type(e).__name__, file=sys.stderr, flush=True)
        try:
            conn.sendall(b"HTTP/1.1 502 Bad Gateway\r\nContent-Type: text/plain\r\nConnection: close\r\n\r\npreview proxy error\n")
        except Exception:
            pass
    finally:
        try: conn.close()
        except Exception: pass

def main():
    srv = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    srv.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    srv.bind(LISTEN); srv.listen(64)
    print("cordon preview proxy on %s:%d" % LISTEN, file=sys.stderr, flush=True)
    while True:
        c, _ = srv.accept()
        threading.Thread(target=handle, args=(c,), daemon=True).start()

if __name__ == "__main__":
    main()
