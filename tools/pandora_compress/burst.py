#!/usr/bin/env python3
"""Burst workload: replay the live service query log (queries.jsonl) against
a base URL as fast as sequential requests allow; record latencies.
Usage: burst.py <base_url> <queries.jsonl> <latency_out.jsonl> [limit]
"""
import sys, json, time, urllib.request
BASE, LOG, OUT = sys.argv[1], sys.argv[2], sys.argv[3]
LIMIT = int(sys.argv[4]) if len(sys.argv) > 4 else 100000
rows = []
for ln in open(LOG):
    ln = ln.strip()
    if not ln: continue
    try: r = json.loads(ln)
    except Exception: continue
    if r.get("ep") in ("atom", "search") and r.get("q"): rows.append(r)
rows = rows[:LIMIT]
out = open(OUT, "w"); n = 0; errs = 0
t_start = time.perf_counter()
for r in rows:
    if r["ep"] == "atom": path, payload = "/v1/atom", {"term": r["q"]}
    else: path, payload = "/v1/search", {"query": r["q"], "limit": 5}
    data = json.dumps(payload).encode()
    req = urllib.request.Request(BASE + path, data=data, headers={"Content-Type": "application/json"})
    t0 = time.perf_counter()
    try:
        with urllib.request.urlopen(req, timeout=30) as resp: resp.read()
    except Exception: errs += 1
    ms = (time.perf_counter() - t0) * 1000.0
    out.write(json.dumps({"ep": r["ep"], "ms": round(ms, 3), "q": r["q"]}) + "\n")
    n += 1
wall = time.perf_counter() - t_start
print(f"BURST n={n} unavailable_errors={errs} wall_s={wall:.2f}")
