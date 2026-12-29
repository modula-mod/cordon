#!/usr/bin/env python3
"""Pandora Compress EXPERIMENT: paged serving from the PCAPX lossless pack.
Separate port (default 18774). Does NOT touch the live pandora-db.service.
Replicates pandora_db.cor semantics exactly (IDF scoring, freq cap 2,
abstention rule, atom variants + synonyms) but decompresses only the
blocks a query touches, held in a bounded LRU cache.
Endpoints: GET /health, GET /stats, POST /v1/atom, POST /v1/search
"""
import sys, os, json, zlib, math, time, bisect
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pack import load_dir

PACK = sys.argv[1]; PIDX = sys.argv[2]; PORT = int(sys.argv[3]) if len(sys.argv) > 3 else 18774
CACHE_MAX_BLOCKS = 96

D = load_dir(PACK)
FILES = {fe["name"]: fe for fe in D["files"]}
PF = open(PACK, "rb")
PX = json.load(open(PIDX))
TOTAL_RAW = sum(fe["size"] for fe in FILES.values())

import threading
LOCK = threading.Lock()
cache = {}          # (file, blk) -> bytes
cache_order = []    # LRU list
stats = {"decompressed_blocks": 0, "block_requests": 0, "queries": 0}

def get_block(name, bi):
    key = (name, bi)
    with LOCK:
        stats["block_requests"] += 1
        if key in cache:
            cache_order.remove(key); cache_order.append(key)
            return cache[key]
        b = FILES[name]["blocks"][bi]
        PF.seek(b["pack_off"]); comp = PF.read(b["clen"])
        raw = zlib.decompress(comp)
        assert len(raw) == b["rlen"]
        cache[key] = raw; cache_order.append(key)
        stats["decompressed_blocks"] += 1
        while len(cache) > CACHE_MAX_BLOCKS:
            old = cache_order.pop(0); del cache[old]
        return raw

def cached_raw_bytes():
    with LOCK: return sum(len(v) for v in cache.values())

def lines_of(name, bi):
    return get_block(name, bi).decode("utf-8", "surrogateescape").split("\n")

# sources loaded at startup (single small block set)
SOURCES = []
for bi in range(len(FILES["sources.txt"]["blocks"])):
    for line in lines_of("sources.txt", bi):
        if line.startswith("SRC|"):
            f = line.split("|")
            if len(f) >= 6: SOURCES.append({"id": f[1], "title": f[2], "domain": f[3], "era": f[4]})
SRC_IDX = {s["id"]: i for i, s in enumerate(SOURCES)}
NCH = PX["n_chunks"]

def vmhwm_kb():
    for line in open("/proc/self/status"):
        if line.startswith("VmHWM:"): return int(line.split()[1])
    return -1

# ---------- atoms ----------
def parse_atom_line(line):
    pc = line.find("|concept=", 5); pp = line.find("|pos=", pc)
    pl = line.find("|loc=", pp); pm = line.find("|meaning=", pl)
    if min(pc, pp, pl, pm) < 0: return None
    loc_end = line.find("|", pl + 5)
    return {"atom": line[8:pc], "concept": line[pc+9:pp], "pos": line[pp+5:pl],
            "loc": int(line[pl+5:loc_end]), "meaning": line[pm+9:]}

def atom_ord_of(block_bi, line_idx_in_block_atoms):
    return PX["atoms_block_start_ord"][block_bi] + line_idx_in_block_atoms

def synonyms(atom_ord):
    out = []
    for nm in PX["links"].get(str(atom_ord), []):
        if nm not in out: out.append(nm)
        if len(out) >= 12: break
    return out

def atom_query(raw_term):
    term = raw_term.strip().lower()
    blocks = PX["concept_block"].get(term)
    if not blocks:
        v1 = term.replace(" ", "-")
        if v1 != term: term, blocks = v1, PX["concept_block"].get(v1)
    if not blocks:
        v2 = term.replace("-", " ")
        if v2 != term: term, blocks = v2, PX["concept_block"].get(v2)
    hits = []
    if blocks:
        for bi in blocks:
            ai = -1
            for line in lines_of("atoms.txt", bi):
                if line.startswith("ATOM|"):
                    ai += 1
                    a = parse_atom_line(line)
                    if a and a["concept"] == term:
                        a2 = dict(a); a2["source"] = "websters-1913"
                        a2["source_title"] = "Webster's Revised Unabridged Dictionary"
                        a2["era"] = "1913"
                        a2["synonyms"] = synonyms(atom_ord_of(bi, ai))
                        hits.append(a2)
    return {"api": "pandora-db/1", "type": "atom", "term": term, "count": len(hits), "hits": hits}

# ---------- search ----------
def tokenise(q):
    out = []; cur = []
    s = q.lower()
    for ch in s + " ":
        if ("a" <= ch <= "z") or ("0" <= ch <= "9") or ch == "'":
            cur.append(ch)
        else:
            if len(cur) >= 3:
                t = "".join(cur)
                if t not in out: out.append(t)
            cur = []
    return out

def term_postings(term):
    loc = PX["term_loc"].get(term)
    if loc is None: return None
    bi, off, ln = loc
    raw = get_block("index.txt", bi)
    line = raw[off:off+ln].decode("utf-8", "surrogateescape")
    bar = line.find("|", 5)
    rest = line[bar+1:]
    posts = []
    if rest:
        for pair in rest.split(","):
            o, fr = pair.split(":"); posts.append((int(o), int(fr)))
    return posts

def chunk_meta(ord_):
    starts = PX["meta_block_start_ord"]
    bi = bisect.bisect_right(starts, ord_) - 1
    raw = get_block("chunkmeta.txt", bi)
    off = PX["meta_line_off"][ord_]; ln = PX["meta_line_len"][ord_]
    f = raw[off:off+ln].decode("utf-8", "surrogateescape").split("|")
    return {"src": f[2], "off": int(f[3]), "blob": int(f[4]), "len": int(f[5])}

def chunk_text(blob_off, length):
    starts = PX["files"]["chunks.txt"]["block_starts"]
    bi = bisect.bisect_right(starts, blob_off) - 1
    data = get_block("chunks.txt", bi)
    off_in = blob_off - starts[bi]
    if off_in + length <= len(data):
        return data[off_in:off_in+length]
    # spans into next block
    rest = data[off_in:]
    need = length - len(rest); nxt = bi + 1
    while need > 0 and nxt < len(starts):
        d2 = get_block("chunks.txt", nxt); rest += d2[:need]; need -= min(need, len(d2)); nxt += 1
    return rest[:length]

def search_query(query, limit):
    limit = max(1, min(10, limit))
    terms = tokenise(query)
    score = {}; dist = {}; rare = {}
    for t in terms:
        posts = term_postings(t)
        if posts is None: continue
        df = len(posts)
        w = int(100.0 * math.log(1.0 + NCH / df) + 0.5) if df else 0
        for o, fr in posts:
            score[o] = score.get(o, 0) + w * min(fr, 2)
            dist[o] = dist.get(o, 0) + 1
            if df <= 1023: rare[o] = 1
    cands = [(score[o] + 10 * dist[o], o) for o in score if dist[o] >= 2 and rare.get(o)]
    cands.sort(key=lambda x: (-x[0], x[1]))
    hits = []
    for sc, o in cands[:limit]:
        m = chunk_meta(o)
        if not m: continue
        si = SRC_IDX.get(m["src"], -1)
        s = SOURCES[si] if si >= 0 else {"id": m["src"], "title": "", "domain": "", "era": ""}
        tlen = min(m["len"], 700)
        text = chunk_text(m["blob"], tlen).decode("utf-8", "surrogateescape")
        hits.append({"chunk": f"{m['src']}:{o}", "ord": o, "source": m["src"],
                     "title": s["title"], "domain": s["domain"], "era": s["era"],
                     "score": sc, "off": m["off"], "text": text})
    return {"api": "pandora-db/1", "type": "search", "query": query, "count": len(hits), "hits": hits}

class H(BaseHTTPRequestHandler):
    def log_message(self, *a): pass
    def _send(self, obj, code=200):
        body = json.dumps(obj).encode()
        self.send_response(code); self.send_header("Content-Type", "application/json")
        self.send_header("Content-Length", str(len(body))); self.end_headers()
        self.wfile.write(body)
    def do_GET(self):
        if self.path == "/health":
            self._send({"api": "pandora-db/1", "status": "ok", "atoms": PX["n_atoms"],
                        "concepts": PX["n_concepts"], "chunks": NCH, "terms": PX["n_terms"],
                        "sources": PX["n_sources"], "mode": "paged-experiment"})
        elif self.path == "/stats":
            cb = cached_raw_bytes()
            self._send({"cached_blocks": len(cache), "cached_raw_bytes": cb,
                        "corpus_raw_bytes": TOTAL_RAW,
                        "residency_pct": round(100.0 * cb / TOTAL_RAW, 3),
                        "decompressed_blocks_total": stats["decompressed_blocks"],
                        "block_requests": stats["block_requests"], "queries": stats["queries"],
                        "unavailable_errors": stats.get("unavailable", 0),
                        "vmhwm_kb": vmhwm_kb(), "pack_bytes": os.path.getsize(PACK)})
        else:
            self._send({"error": "not found"})
    def do_POST(self):
        n = int(self.headers.get("Content-Length", 0))
        try: req = json.loads(self.rfile.read(n) or b"{}")
        except Exception: req = {}
        stats["queries"] += 1
        # Four-state doctrine: a block-fetch / decompression / paging failure
        # is UNAVAILABLE (an error state), NEVER an empty result (UNKNOWN).
        try:
            if self.path == "/v1/atom": self._send(atom_query(str(req.get("term", ""))))
            elif self.path == "/v1/search": self._send(search_query(str(req.get("query", "")), int(req.get("limit", 5))))
            else: self._send({"error": "not found"})
        except Exception as e:
            stats["unavailable"] = stats.get("unavailable", 0) + 1
            import traceback; traceback.print_exc()
            print(f"UNAVAILABLE path={self.path} err={type(e).__name__}: {e}", flush=True)
            self._send({"api": "pandora-db/1", "state": "UNAVAILABLE",
                        "error": f"paged store failure: {type(e).__name__}: {e}"}, code=503)

if __name__ == "__main__":
    print(f"PAGED-EXPERIMENT READY port={PORT} pack={PACK} raw={TOTAL_RAW}", flush=True)
    ThreadingHTTPServer(("127.0.0.1", PORT), H).serve_forever()
