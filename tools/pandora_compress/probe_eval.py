#!/usr/bin/env python3
"""Probe evaluator mirroring tools/pandora_client.cor pandora_ask exactly,
against any pandora-db base URL. Prints per-request latencies as JSON lines
to a file, and the summary rates.
Usage: probe_eval.py <base_url> <probes.txt> <latency_out.jsonl>
"""
import sys, json, time, urllib.request

BASE = sys.argv[1]; PROBES = sys.argv[2]; LATOUT = open(sys.argv[3], "w")
IGNORE = set(" who what when where which how the an a tell says say did does do is was are will can you me to at of from in with and on for about now my our this that it its there please give find show read according source sources document documents file attached upload uploaded using search research look up quote cite references explain much many any available information regarding would like your also then more s again define meaning means called ".split())

UNAVAILABLE = object()  # four-state doctrine: transport/upstream failure != UNKNOWN (empty)

def post(path, payload, ep):
    data = json.dumps(payload).encode()
    req = urllib.request.Request(BASE + path, data=data, headers={"Content-Type": "application/json"})
    t0 = time.perf_counter()
    body = None; failed = False
    try:
        with urllib.request.urlopen(req, timeout=30) as r: body = r.read().decode()
    except Exception:
        failed = True
    ms = (time.perf_counter() - t0) * 1000.0
    LATOUT.write(json.dumps({"ep": ep, "ms": round(ms, 3), "q": payload.get("term") or payload.get("query"),
                             "state": "UNAVAILABLE" if failed else "OK"}) + "\n"); LATOUT.flush()
    if failed or body is None: return UNAVAILABLE
    try: return json.loads(body)
    except Exception: return UNAVAILABLE

def words(text):
    out = []; cur = []
    for ch in text.lower() + " ":
        if ("a" <= ch <= "z") or ("0" <= ch <= "9") or ord(ch) >= 128 or ch == "-":
            cur.append(ch)
        else:
            if cur:
                w = "".join(cur).strip("-")
                if w: out.append(w)
            cur = []
    return out

def terms(q):
    out = []
    for w in words(q):
        if w in IGNORE: continue
        if w not in out: out.append(w)
    return out

def def_target(q):
    w = words(q)
    if not w: return None
    rest = None
    if w[0] == "define" and len(w) >= 2: rest = w[1:]
    elif w[0] == "meaning" and len(w) >= 3 and w[1] == "of": rest = w[2:]
    elif w[0] == "what" and len(w) >= 3 and w[1] in ("is", "are"): rest = w[2:]
    elif w[0] == "what" and len(w) >= 4 and w[1] == "does" and w[-1] == "mean": rest = w[2:-1]
    else: return None
    t = terms(" ".join(rest)) if rest else []
    # pandora_def_target filters stopwords from rest words directly (dedup, order kept)
    t = []
    for x in rest:
        if x in IGNORE: continue
        if x not in t: t.append(x)
    if not t: return None
    return " ".join(t)

def atom(term):
    r = post("/v1/atom", {"term": term}, "atom")
    if r is UNAVAILABLE: raise RuntimeError("UNAVAILABLE")
    if not r or r.get("count", 0) == 0 or not r.get("hits"): return None
    return r

def search(query, limit=5):
    r = post("/v1/search", {"query": query, "limit": limit}, "search")
    if r is UNAVAILABLE: raise RuntimeError("UNAVAILABLE")
    if not r or r.get("count", 0) == 0 or not r.get("hits"): return None
    return r

def ask(q):
    tgt = def_target(q)
    if tgt:
        r = atom(tgt)
        if r: return ("atom", r)
        r = search(tgt)
        if r: return ("search", r)
        return ("none", None)
    ts = terms(q)
    if not ts: return ("none", None)
    q1 = " ".join(ts)
    r = search(q1)
    if r: return ("search", r)
    reduced = (ts[0] + " " + ts[1]) if len(ts) >= 2 else max(ts, key=len)
    if reduced != q1:
        r = search(reduced)
        if r: return ("search", r)
    if len(ts) >= 3:
        longest = max(ts, key=len)
        if longest != q1 and longest != reduced:
            r = search(longest)
            if r: return ("search", r)
    return ("none", None)

def norm(s):
    return " ".join(s.lower().split())

def main():
    lines = [ln.rstrip("\n") for ln in open(PROBES) if ln.strip()]
    ans_t = ans_ok = abs_t = abs_ok = unavail = 0
    for i, ln in enumerate(lines):
        f = ln.split("\t")
        if len(f) != 3: print(f"PROBE {i+1} FAIL malformed"); continue
        q, exp, src = f
        try:
            kind, r = ask(q)
        except RuntimeError:
            unavail += 1
            print(f"PROBE {i+1} UNAVAILABLE :: {q}")
            if exp == "ABSTAIN": abs_t += 1
            else: ans_t += 1
            continue
        if exp == "ABSTAIN":
            abs_t += 1; ok = kind == "none"; abs_ok += ok
        else:
            ans_t += 1
            txt = ""
            src_ok = src == "-"
            if r:
                for h in r["hits"]:
                    txt += h.get("meaning", "") + "\n" + h.get("text", "") + "\n"
                    if h.get("source") == src: src_ok = True
            ok = kind != "none" and norm(exp) in norm(txt) and src_ok
            ans_ok += ok
        print(f"PROBE {i+1} {'PASS' if ok else 'FAIL'} kind={kind} :: {q}")
    print(f"ANSWERABLE {ans_ok}/{ans_t}")
    print(f"ABSTAIN {abs_ok}/{abs_t}")
    print(f"UNAVAILABLE {unavail} (counted separately; never scored as UNKNOWN/empty)")

if __name__ == "__main__":
    main()
