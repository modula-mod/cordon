#!/usr/bin/env python3
"""Pandora public proxy (pandora-public/1).

Sits between nginx (pandora.modula.digital) and the loopback-only
Pandora DB service on 127.0.0.1:18773. The upstream stays localhost-only;
this proxy is the only public path to it and enforces:
 - allowlist only: GET /health, GET /v1/stats, POST /v1/search, POST /v1/atom
 - all other methods/paths: 404/405
 - request body <= 4096 bytes; query/term <= 200 chars
 - search limit capped server-side at 10 regardless of client request
 - per-IP rate limit: 60 requests / 60s sliding window (429 on excess)
 - public query log: /srv/pandora-public/logs/public-queries.jsonl
   (public traffic only; separate from the preview's private log)
 - /v1/stats build field stripped (internal paths/hashes not public)
 - Four-States Doctrine (docs/PANDORA-DB-API.md): every JSON body carries
   an explicit "state": OK (evidence found), UNKNOWN (the DB answered,
   count:0 - nothing there), UNAVAILABLE (upstream 18773 unreachable or
   in error: HTTP 503, never a count:0 body), DENIED (rate-limit,
   method/path or request refusal: 429/404/405/400/413).
"""
import json, time, threading, urllib.request, urllib.error
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from collections import defaultdict, deque

UPSTREAM = "http://127.0.0.1:18773"
LISTEN = ("127.0.0.1", 18774)
MAX_BODY = 4096
MAX_LIMIT = 10
DEFAULT_LIMIT = 5
RATE_MAX = 60
RATE_WINDOW = 60.0
LOG_PATH = "/srv/pandora-public/logs/public-queries.jsonl"

_lock = threading.Lock()
_hits = defaultdict(deque)
_log_lock = threading.Lock()

def rate_ok(ip):
    now = time.time()
    with _lock:
        q = _hits[ip]
        while q and q[0] <= now - RATE_WINDOW:
            q.popleft()
        if len(q) >= RATE_MAX:
            return False
        q.append(now)
        return True

def log_public(ip, kind, detail, count):
    rec = {"ts": int(time.time()), "ip": ip, "kind": kind, "detail": detail[:200], "count": count, "surface": "public"}
    try:
        with _log_lock:
            with open(LOG_PATH, "a", encoding="utf-8") as f:
                f.write(json.dumps(rec, ensure_ascii=False) + "\n")
    except Exception:
        pass

def upstream(method, path, body=None):
    req = urllib.request.Request(UPSTREAM + path, data=body, method=method,
                                 headers={"Content-Type": "application/json"})
    with urllib.request.urlopen(req, timeout=5) as r:
        return r.status, r.read()

class H(BaseHTTPRequestHandler):
    server_version = "pandora-public/1"
    def log_message(self, *a):
        pass
    def client_ip(self):
        xff = self.headers.get("X-Forwarded-For", "")
        if xff:
            return xff.split(",")[0].strip()[:64]
        return self.client_address[0]
    def send_json(self, code, obj):
        data = json.dumps(obj, ensure_ascii=False).encode("utf-8")
        self.send_response(code)
        self.send_header("Content-Type", "application/json; charset=utf-8")
        self.send_header("Content-Length", str(len(data)))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        self.wfile.write(data)
    def reject(self, code, msg, state="DENIED"):
        self.send_json(code, {"api": "pandora-public/1", "error": msg, "state": state, "count": 0, "hits": []})
    def unavailable(self):
        # UNAVAILABLE is a distinct state: HTTP 503 and NO count:0 body -
        # an unreachable upstream must never look like an empty result.
        self.send_json(503, {"api": "pandora-public/1", "error": "upstream unavailable", "state": "UNAVAILABLE"})
    def forward_ok(self, code, data):
        # Successful upstream answer: make the state explicit.
        try:
            obj = json.loads(data)
            if isinstance(obj, dict):
                if "count" in obj:
                    obj["state"] = "OK" if (obj.get("count") or 0) > 0 else "UNKNOWN"
                else:
                    obj.setdefault("state", "OK")
                return self.send_json(code, obj)
        except Exception:
            pass
        self.send_response(code); self.send_header("Content-Type","application/json; charset=utf-8"); d=data; self.send_header("Content-Length",str(len(d))); self.send_header("Cache-Control","no-store"); self.end_headers(); self.wfile.write(d)
    def do_GET(self):
        ip = self.client_ip()
        if not rate_ok(ip):
            return self.reject(429, "rate limit exceeded: 60 requests per minute per IP")
        if self.path == "/health":
            try:
                st, data = upstream("GET", "/health")
                log_public(ip, "health", "", -1)
                return self.forward_ok(st, data)
            except Exception:
                return self.unavailable()
            return
        if self.path == "/v1/stats":
            try:
                st, data = upstream("GET", "/v1/stats")
                obj = json.loads(data)
                obj.pop("build", None)
                obj["state"] = "OK"
                log_public(ip, "stats", "", -1)
                return self.send_json(200, obj)
            except Exception:
                return self.unavailable()
        return self.reject(404, "not found")
    def do_POST(self):
        ip = self.client_ip()
        if self.path not in ("/v1/search", "/v1/atom"):
            return self.reject(404, "not found")
        if not rate_ok(ip):
            return self.reject(429, "rate limit exceeded: 60 requests per minute per IP")
        try:
            length = int(self.headers.get("Content-Length") or 0)
        except Exception:
            length = 0
        if length <= 0 or length > MAX_BODY:
            return self.reject(413, "request body must be 1..4096 bytes")
        body = self.rfile.read(length)
        try:
            payload = json.loads(body)
            if not isinstance(payload, dict):
                raise ValueError("object required")
        except Exception:
            return self.reject(400, "invalid JSON")
        if self.path == "/v1/search":
            q = payload.get("query")
            if not isinstance(q, str) or not q.strip() or len(q) > 200:
                return self.reject(400, "query must be a non-empty string up to 200 characters")
            try:
                lim = int(payload.get("limit", DEFAULT_LIMIT))
            except Exception:
                lim = DEFAULT_LIMIT
            lim = max(1, min(lim, MAX_LIMIT))
            fwd = json.dumps({"query": q.strip(), "limit": lim}).encode()
            kind, detail = "search", q.strip()
        else:
            t = payload.get("term")
            if not isinstance(t, str) or not t.strip() or len(t) > 200:
                return self.reject(400, "term must be a non-empty string up to 200 characters")
            fwd = json.dumps({"term": t.strip()}).encode()
            kind, detail = "atom", t.strip()
        try:
            st, data = upstream("POST", self.path, fwd)
        except Exception:
            return self.unavailable()
        try:
            cnt = json.loads(data).get("count", -1)
        except Exception:
            cnt = -1
        log_public(ip, kind, detail, cnt)
        return self.forward_ok(st, data)
    def _method_not_allowed(self):
        return self.reject(405, "method not allowed: Pandora is read-only")
    do_PUT = _method_not_allowed
    do_DELETE = _method_not_allowed
    do_PATCH = _method_not_allowed
    do_OPTIONS = _method_not_allowed
    do_HEAD = _method_not_allowed

if __name__ == "__main__":
    ThreadingHTTPServer(LISTEN, H).serve_forever()
