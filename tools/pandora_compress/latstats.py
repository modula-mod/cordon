#!/usr/bin/env python3
import sys, json
vals = []
for path in sys.argv[1:]:
    for ln in open(path):
        vals.append(json.loads(ln)["ms"])
vals.sort()
n = len(vals)
def pct(p): return vals[min(n - 1, int(p * n))]
print(f"n={n} p50={pct(0.50):.3f}ms p95={pct(0.95):.3f}ms max={vals[-1]:.3f}ms mean={sum(vals)/n:.3f}ms")
