#!/usr/bin/env python3
"""pandora_derived_probe.py - before/after probe measurement for the
Pandora derived layer. TEST HARNESS ONLY: the live service is not
modified. Baseline replicates pandora_ask (tools/pandora_client.cor)
over HTTP: definition intent -> atom, else search passes 1-3.
With-derived: the admitted artefacts in the derived store are searched
as an auxiliary index (distinct query-term matches, >=2 required, the
same spirit as the service abstention rule); a matching artefact
retrieves its SOURCE chunk text, which is what is checked for the
expected substring - derived text itself is never treated as the source.
Usage: pandora_derived_probe.py <probes.txt> <artefacts.jsonl>
"""
import json, re, sys, urllib.request

STOP = set("""who what when where which how the an a tell says say did does do is was are will can you me to at of
from in with and on for about now my our this that it its there please give find show read according source sources
document documents file attached upload uploaded using search research look up quote cite references explain much
many any available information regarding would like your also then more s again define meaning means called""".split())

def api(ep, obj):
    r = urllib.request.Request("http://127.0.0.1:18773/v1/" + ep,
        data=json.dumps(obj).encode(), headers={"Content-Type": "application/json"})
    try:
        return json.load(urllib.request.urlopen(r, timeout=10))
    except Exception:
        return {}

def terms(q):
    return [w for w in re.findall(r"[a-z][a-z\-']+", q.lower()) if w not in STOP]

def def_target(q):
    ql = q.strip().lower().rstrip("?.")
    for pat in (r"what is an? (.+)", r"what are (.+)", r"define (.+)", r"meaning of (.+)", r"what does (.+) mean"):
        m = re.fullmatch(pat, ql)
        if m:
            t = [w for w in m.group(1).split() if w not in STOP]
            return " ".join(t)
    return None

def ask(q):
    """Returns (kind, hit_texts, sources). kind: atom|search|none."""
    t = def_target(q)
    if t:
        d = api("atom", {"term": t})
        if d.get("count"):
            return "atom", [h["meaning"] for h in d["hits"]], [h["source"] for h in d["hits"]]
    ts = terms(q)
    if not ts:
        return "none", [], []
    d = api("search", {"query": " ".join(ts), "limit": 5})
    if d.get("count"):
        return "search", [h["text"] for h in d["hits"]], [h["source"] for h in d["hits"]]
    red = ts[:2] if len(ts) >= 2 else [max(ts, key=len)]
    d = api("search", {"query": " ".join(red), "limit": 5})
    if d.get("count"):
        return "search", [h["text"] for h in d["hits"]], [h["source"] for h in d["hits"]]
    if len(ts) >= 3:
        d = api("search", {"query": max(ts, key=len), "limit": 5})
        if d.get("count"):
            return "search", [h["text"] for h in d["hits"]], [h["source"] for h in d["hits"]]
    return "none", [], []

def load_chunks():
    chunks, cur, buf = {}, None, []
    for line in open("/srv/pandora-db/data/chunks.txt", encoding="utf-8", errors="replace"):
        m = re.match(r"CHUNK\|(\d+)\|([^|]+)\|(\d+)\|", line)
        if m:
            if cur is not None:
                chunks[cur] = " ".join("".join(buf).split())
            cur = (m.group(2), int(m.group(1))); buf = []
        else:
            buf.append(line)
    if cur is not None:
        chunks[cur] = " ".join("".join(buf).split())
    return chunks  # (source, ord) -> text

def load_df():
    df = {}
    for line in open("/srv/pandora-db/data/index.txt", encoding="utf-8", errors="replace"):
        p = line.rstrip("\n").split("|")
        if len(p) == 3 and p[0] == "TERM":
            df[p[1]] = p[2].count(",") + 1 if p[2] else 0
    return df

def main():
    probes = [l.rstrip("\n").split("\t") for l in open(sys.argv[1]) if l.strip()]
    arts = [json.loads(l) for l in open(sys.argv[2])]
    chunks = load_chunks()
    df = load_df()
    atom_text = {}
    res = {"base": [0, 0, 0, 0], "der": [0, 0, 0, 0]}  # ans_ok, ans_tot, abs_ok, abs_tot
    flips = []
    for i, (q, exp, src) in enumerate(probes, 1):
        abstain = exp == "ABSTAIN"
        kind, texts, srcs = ask(q)
        base_hit = kind != "none" and any(exp.lower() in " ".join(texts).lower() for _ in [0]) and (src == "-" or src in srcs)
        base_hit = False
        if kind != "none" and (src == "-" or src in srcs):
            joined = " ".join(" ".join(texts).split()).lower()
            base_hit = exp.lower() in joined
        # derived auxiliary index
        ts = set(terms(q))
        dt = def_target(q)
        if dt:
            ts |= set(dt.split())
        best = []
        for a in arts:
            atext = (a["text"] + " " + a["title"] + " " + a["ref"]).lower()
            matched = {t for t in ts if t in atext or t.rstrip("s") in atext}
            # derived hits obey the same abstention discipline as the
            # service: >=2 distinct terms AND >=1 discriminative term
            # (df <= 1023 in the Pandora index, ~1% of chunks).
            disc = {t for t in matched if df.get(t, 0) <= 1023}
            if (len(matched) >= 2 and disc) or (dt and a["source"] == "websters-1913" and dt in atext):
                best.append(a)
        der_hit = base_hit
        der_answered = kind != "none"
        if best:
            der_answered = True
            for a in best:
                if a["source"] == "websters-1913":
                    d = api("atom", {"term": dt or ""}) if dt else {}
                    txts = [h["meaning"] for h in d.get("hits", [])]
                    if src == "websters-1913" and any(exp.lower() in " ".join(t.split()).lower() for t in txts):
                        der_hit = True
                else:
                    s, o = a["ref"].rsplit(":", 1)
                    ctxt = chunks.get((s, int(o)), "")
                    if (src == "-" or src == s) and exp.lower() in " ".join(ctxt.split()).lower():
                        der_hit = True
        for key, hit, answered in (("base", base_hit, kind != "none"), ("der", der_hit, der_answered)):
            if abstain:
                res[key][3] += 1
                if not answered:
                    res[key][2] += 1
            else:
                res[key][1] += 1
                if hit:
                    res[key][0] += 1
        if base_hit != der_hit:
            flips.append(f"probe {i} ({q[:40]}): base={base_hit} derived={der_hit}")
    for k in ("base", "der"):
        a, at, b, bt = res[k]
        print(f"{k}: answerable {a}/{at}  abstain-correct {b}/{bt}")
    print("flips:")
    for f in flips:
        print(" ", f)

if __name__ == "__main__":
    main()
