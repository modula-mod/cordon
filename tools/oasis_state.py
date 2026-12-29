#!/usr/bin/env python3
"""oasis_state.py — Pandora Oasis v0: the living state layer (offline machinery).

Pandora Oasis is the next family of Pandora: a system of state above the frozen
library. Originals are NEVER written: this tool only reads /srv/pandora-db/data,
/srv/pandora-db/staging/atoms.txt, the derived layer and the query logs, and
writes only inside /srv/pandora-oasis/. Components reference originals by id and
by the input hashes recorded in the manifest — nothing is copied-and-edited.

State model (v0):
  component = atom (Webster 1913 sense) | chunk (passage) | derived artefact
  every component has: identity, provenance (source + era), salience,
  links to related components, and a position (rank by salience) that changes
  from cycle to cycle.

Signals (documented weights, all in tools/oasis_state.py SAL section):
  demand        — ANONYMISED AGGREGATE retrieval counts only (Andrei's
                  boundary, 2026-12-29 20:32): the scheduled `next` cycle
                  extracts only endpoint + count fields from the query
                  logs (query text and client ip are never deserialised),
                  aggregates them across sessions into (log, endpoint)
                  buckets, retains no user or session identifier, and
                  lets a bucket influence shared state only once it
                  passes AGG_THRESHOLD independent retrieval events
                  (rare-query suppression; sub-threshold buckets are
                  counted and logged as numbers only). The logs carry no
                  per-component retrieved ids, so the scheduled cycle's
                  per-component demand term is suppressed (zero). The
                  tranche demand in base.tsv columns 5..7 is the
                  pre-refinement build's record, kept for reproducibility
                  of the v0/v1 measurements; the scheduled cycle purges
                  its derived state and never rebuilds it.
  corroboration — distinct independent sources discussing the same subject
                  (atom: sources containing the headword term; chunk: sources
                  containing the chunk's rarest term).
  contradiction — components in a reconciliation record get a contested flag
                  and a salience lift from cycle 2 on: conflict is surfaced,
                  never buried.
  era           — carried as provenance on every record and every link target;
                  used as provenance in reconciliations, not as a ranking veto.

Motion: `cycle N` performs ONE bounded pass and exits (no daemon). Demand is
absorbed in three chronological tranches of the real query logs (cycle k sees
tranches 1..k), contested flags enter at cycle 2, and each cycle applies one
link-propagation step (salience diffuses 15% toward the neighbourhood mean).
Positions are recomputed every cycle; snapshots and cycle logs record the
evolution.

Subcommands:
  build   ingest originals -> base state (cycle 0), demand model, links
  recon   detect candidate reconciliations -> reconciliations.jsonl
  cycle N apply tranche N + propagation -> state for cycle N (N = 1..3)
  next    one continuous-motion cycle (the scheduled path): absorb
          query-log lines appended since the last cycle as AGGREGATE
          counts only (see the demand signal above), recompute,
          propagate, write state + a compact rotated snapshot
  all     build + recon + cycles 1..3

v1 serving change: write_state also emits chunk_dyn_salience.tsv /
atom_dyn_salience.tsv — the DYNAMIC salience (corroboration + contested,
static IDF base removed; the experiments in docs/PANDORA-OASIS-V1.md also
measured a demand term, which the aggregate-only privacy rule has since
suppressed in the scheduled cycle). Serving normalises dyn within each
query's candidate set (see tools/oasis_probe.cor / pandora_db.cor).

Serving files rewritten every cycle (read by tools/oasis_probe.cor):
  state/chunk_salience.tsv, state/atom_salience.tsv
Static after build/recon:
  state/components.tsv (rewritten per cycle), state/links.tsv,
  state/concept_recon.tsv, state/base.tsv, state/oasis_manifest.json
"""

import json
import math
import os
import re
import sys
from array import array

DATA = "/srv/pandora-db/data"
ATOMS = "/srv/pandora-db/staging/atoms.txt"
DERIVED = "/srv/pandora-db/derived/artefacts.jsonl"
LOG1 = "/srv/pandora-db/logs/queries.jsonl"
LOG2 = "/srv/pandora-public/logs/public-queries.jsonl"
OASIS = "/srv/pandora-oasis"
STATE = os.path.join(OASIS, "state")
CYCLES = os.path.join(OASIS, "cycles")

# ---- salience weights (SAL) ----
W_ATOM_BASE = 100.0
W_CHUNK_WSUM = 30.0        # chunk base = (top-3 term IDF weights) / this
W_DERIVED_BASE = 50.0
W_DERIVED_REF = 40.0
W_CORRO = 8.0              # * log1p(corroboration)
W_DEMAND = 12.0            # * log1p(demand) — legacy build/cycle path only;
                           # the scheduled `next` cycle never uses it (see
                           # the aggregate-only privacy mechanism there)
W_CONTESTED = 15.0
AGG_THRESHOLD = 25         # rare-query suppression: a signal bucket may
                           # influence shared state only once it aggregates
                           # >= this many independent retrieval events
                           # across sessions (Andrei, 2026-12-29 20:32)
PROPAGATION = 0.15
DEMAND_DF_CAP = 20000      # demanded terms with larger df are not expanded
RARE_LINK_DF_MAX = 12      # chunk<->chunk links from terms with 2<=df<=this
CORRO_DF_CAP = 4096        # postings scanned per term for corroboration sets

NUM_RE = re.compile(r"\d{1,3}(?:,\d{3})+(?:\.\d+)?|\d+\.\d+|\d+")
STOP = set(("who what when where which how the an a tell says say did does do is was are will can you me "
            "to at of from in with and on for about now my our this that it its there please give find show "
            "read according source sources document documents file attached upload uploaded using search "
            "research look up quote cite references explain much many any available information regarding "
            "would like your also then more s again define meaning means called is are was were be been "
            "it in on at by for as or and the a an to").split())


def tokenise(q):
    """Mirror of pd_tokenise (pandora_db.cor): lowercase [a-z0-9'] runs, len>=3, dedup."""
    out, cur = [], []
    s = q.lower()
    for ch in s + " ":
        if ("a" <= ch <= "z") or ("0" <= ch <= "9") or ch == "'":
            cur.append(ch)
        else:
            if len(cur) >= 3:
                t = "".join(cur)
                if t not in out:
                    out.append(t)
            cur = []
    return out


def numbers_in(text):
    out = []
    for m in NUM_RE.finditer(text):
        v = m.group(0).replace(",", "")
        try:
            fv = float(v)
        except ValueError:
            continue
        out.append(str(int(fv)) if fv == int(fv) else str(fv))
    return out


def log1p(x):
    return math.log1p(x)


# ---------------------------------------------------------------- build ----

def load_sources():
    srcs = []          # idx -> dict
    by_id = {}
    with open(os.path.join(DATA, "sources.txt"), encoding="utf-8", errors="replace") as f:
        for line in f:
            if line.startswith("SRC|"):
                p = line.rstrip("\n").split("|")
                d = {"id": p[1], "title": p[2], "domain": p[3], "era": p[4]}
                by_id[p[1]] = len(srcs)
                srcs.append(d)
    return srcs, by_id


def load_chunkmeta(src_by_id):
    ch_src = array("i")
    with open(os.path.join(DATA, "chunkmeta.txt"), encoding="utf-8", errors="replace") as f:
        for line in f:
            if line.startswith("C|"):
                p = line.rstrip("\n").split("|")
                ch_src.append(src_by_id[p[2]])
    return ch_src


def load_atoms():
    atoms = []         # dicts: id, concept, pos, meaning
    concepts = {}      # concept -> [atom row idx]
    with open(ATOMS, encoding="utf-8", errors="replace") as f:
        for line in f:
            if not line.startswith("ATOM|"):
                continue
            kv = {}
            for part in line.rstrip("\n").split("|")[1:]:
                if "=" in part:
                    k, v = part.split("=", 1)
                    kv[k] = v
            row = len(atoms)
            atoms.append({"id": kv.get("id", ""), "concept": kv.get("concept", ""),
                          "pos": kv.get("pos", ""), "meaning": kv.get("meaning", "")})
            concepts.setdefault(kv.get("concept", ""), []).append(row)
    return atoms, concepts


def primary_term(concept):
    toks = tokenise(concept.replace("-", " "))
    if not toks:
        return None
    return max(toks, key=len)


def load_logs():
    """Return (atom_queries, search_queries) as lists of (ts, q), ts-sorted."""
    aq, sq = [], []
    if os.path.exists(LOG1):
        with open(LOG1, encoding="utf-8", errors="replace") as f:
            for line in f:
                try:
                    d = json.loads(line)
                except ValueError:
                    continue
                if d.get("ep") == "atom":
                    aq.append((d.get("ts", 0), d.get("q", "")))
                elif d.get("ep") == "search":
                    sq.append((d.get("ts", 0), d.get("q", "")))
    if os.path.exists(LOG2):
        with open(LOG2, encoding="utf-8", errors="replace") as f:
            for line in f:
                try:
                    d = json.loads(line)
                except ValueError:
                    continue
                if d.get("kind") == "search":
                    sq.append((d.get("ts", 0), d.get("detail", "")))
                elif d.get("kind") == "atom":
                    aq.append((d.get("ts", 0), d.get("detail", "")))
    aq.sort(key=lambda x: x[0])
    sq.sort(key=lambda x: x[0])
    return aq, sq


def tranches(items):
    """Split a ts-sorted list into 3 chronological tranches; return 3 lists."""
    n = len(items)
    return [items[: n // 3], items[n // 3: 2 * n // 3], items[2 * n // 3:]]


def build():
    os.makedirs(STATE, exist_ok=True)
    os.makedirs(CYCLES, exist_ok=True)
    srcs, src_by_id = load_sources()
    ch_src = load_chunkmeta(src_by_id)
    n_chunks = len(ch_src)
    atoms, concepts = load_atoms()
    print(f"sources={len(srcs)} chunks={n_chunks} atoms={len(atoms)} concepts={len(concepts)}")

    # ---- demand model from the query logs (3 chronological tranches) ----
    aq, sq = load_logs()
    print(f"log atom queries={len(aq)} search queries={len(sq)}")
    concept_tr = [dict(), dict(), dict()]   # cumulative handled at cycle time; store per-tranche
    term_tr = [dict(), dict(), dict()]
    aq_tr = tranches(aq)
    sq_tr = tranches(sq)
    for k in range(3):
        for _ts, q in aq_tr[k]:
            ql = q.strip().lower()
            for cand in (ql, ql.replace(" ", "-"), ql.replace("-", " ")):
                if cand in concepts:
                    concept_tr[k][cand] = concept_tr[k].get(cand, 0) + 1
                    break
        for _ts, q in sq_tr[k]:
            for t in tokenise(q):
                term_tr[k][t] = term_tr[k].get(t, 0) + 1
    demanded_terms = set()
    for k in range(3):
        demanded_terms |= set(term_tr[k].keys())
    head_terms = {}    # primary term -> [concepts]
    for c in concepts:
        pt = primary_term(c)
        if pt:
            head_terms.setdefault(pt, []).append(c)

    # ---- index pass A: df/w per term; chunk top-3 weights; chunk rarest term ----
    term_df = {}
    term_w = {}
    t1 = array("f", [0.0]) * n_chunks
    t2 = array("f", [0.0]) * n_chunks
    t3 = array("f", [0.0]) * n_chunks
    min_df = array("i", [1 << 30]) * n_chunks
    rare_term = [""] * n_chunks
    with open(os.path.join(DATA, "index.txt"), encoding="utf-8", errors="replace") as f:
        for line in f:
            if not line.startswith("TERM|"):
                continue
            parts = line.rstrip("\n").split("|", 2)
            if len(parts) < 3:
                continue
            term = parts[1]
            post = parts[2]
            df = post.count(",") + 1 if post else 0
            if df == 0:
                continue
            w = round(100.0 * math.log(1.0 + n_chunks / df))
            term_df[term] = df
            term_w[term] = w
            wf = float(w)
            for pair in post.split(","):
                o = int(pair.split(":")[0])
                if wf > t1[o]:
                    t3[o] = t2[o]; t2[o] = t1[o]; t1[o] = wf
                elif wf > t2[o]:
                    t3[o] = t2[o]; t2[o] = wf
                elif wf > t3[o]:
                    t3[o] = wf
                if df < min_df[o]:
                    min_df[o] = df
                    rare_term[o] = term
    print(f"terms={len(term_df)} pass A done")
    rare_set = set(rare_term)
    rare_set.discard("")

    # ---- index pass B: corroboration sets, headword links, demanded postings,
    #      rare-term chunk<->chunk pair counts ----
    needed = set(head_terms) | demanded_terms | rare_set
    srcsets = {}       # term -> set(source idx)
    head_top = {}      # primary term -> [(freq*w, ord)] top5
    dem_post = {}      # demanded term -> (w, array ord, array freq)
    pair_counts = {}   # (a,b) a<b -> count
    with open(os.path.join(DATA, "index.txt"), encoding="utf-8", errors="replace") as f:
        for line in f:
            if not line.startswith("TERM|"):
                continue
            parts = line.rstrip("\n").split("|", 2)
            if len(parts) < 3:
                continue
            term = parts[1]
            if term not in needed and not (2 <= term_df.get(term, 0) <= RARE_LINK_DF_MAX):
                continue
            post = parts[2]
            pairs = post.split(",")
            df = term_df.get(term, len(pairs))
            w = term_w.get(term, 0)
            if term in needed:
                ss = srcsets.setdefault(term, set())
                for i, pair in enumerate(pairs):
                    if i >= CORRO_DF_CAP:
                        break
                    ss.add(ch_src[int(pair.split(":")[0])])
                if term in head_terms:
                    top = head_top.setdefault(term, [])
                    for pair in pairs:
                        o_s, fq_s = pair.split(":")
                        sc = int(fq_s) * w
                        top.append((sc, int(o_s)))
                    top.sort(reverse=True)
                    del top[5:]
                if term in demanded_terms and df <= DEMAND_DF_CAP:
                    ords = array("i")
                    freqs = array("i")
                    for pair in pairs:
                        o_s, fq_s = pair.split(":")
                        ords.append(int(o_s))
                        freqs.append(int(fq_s))
                    dem_post[term] = (w, ords, freqs)
            if 2 <= df <= RARE_LINK_DF_MAX:
                ords_l = [int(p.split(":")[0]) for p in pairs]
                for i in range(len(ords_l)):
                    for j in range(i + 1, len(ords_l)):
                        a, b = ords_l[i], ords_l[j]
                        if a > b:
                            a, b = b, a
                        key = (a, b)
                        pair_counts[key] = pair_counts.get(key, 0) + 1
    print(f"pass B done: srcsets={len(srcsets)} dem_post={len(dem_post)} pairs={len(pair_counts)}")

    # ---- chunk demand per tranche (cumulative raw weighted counts) ----
    chunk_dem = {}     # ord -> [d1, d2, d3] cumulative
    cum_term = {}
    for k in range(3):
        for t, c in term_tr[k].items():
            cum_term[t] = cum_term.get(t, 0) + c
        # recompute chunk demand from scratch per tranche is O(postings) x3;
        # postings of demanded terms are bounded, so this is cheap.
        acc = {}
        for t, tot in cum_term.items():
            if t not in dem_post:
                continue
            w, ords, freqs = dem_post[t]
            for i in range(len(ords)):
                o = ords[i]
                fq = freqs[i]
                if fq > 2:
                    fq = 2
                acc[o] = acc.get(o, 0.0) + tot * fq * w / 100.0
        for o, v in acc.items():
            row = chunk_dem.setdefault(o, [0.0, 0.0, 0.0])
            row[k] = v
        # fill forward: tranches with no change keep previous cumulative value
        for o, row in chunk_dem.items():
            if row[k] == 0.0 and k > 0:
                row[k] = row[k - 1]
    concept_dem = {}   # concept -> [c1, c2, c3] cumulative
    cum_c = {}
    for k in range(3):
        for c, n in concept_tr[k].items():
            cum_c[c] = cum_c.get(c, 0) + n
        for c, tot in cum_c.items():
            row = concept_dem.setdefault(c, [0, 0, 0])
            row[k] = tot
        for c, row in concept_dem.items():
            if row[k] == 0 and k > 0:
                row[k] = row[k - 1]
    # concept demand also gains the search demand of its primary term
    cum_t2 = {}
    for k in range(3):
        for t, n in term_tr[k].items():
            cum_t2[t] = cum_t2.get(t, 0) + n
        for c in concepts:
            pt = primary_term(c)
            if pt and pt in cum_t2:
                row = concept_dem.setdefault(c, [0, 0, 0])
                row[k] += cum_t2[pt]

    # ---- derived artefacts ----
    derived = []
    atom_ids = {a["id"]: i for i, a in enumerate(atoms)}
    with open(DERIVED, encoding="utf-8", errors="replace") as f:
        for line in f:
            line = line.strip()
            if not line:
                continue
            d = json.loads(line)
            ref = d.get("ref", "")
            target = None
            if ref in atom_ids:
                target = ref
            elif ":" in ref:
                s_id, _, num = ref.partition(":")
                if s_id in src_by_id and num.isdigit():
                    o = int(num)
                    if 0 <= o < n_chunks and srcs[ch_src[o]]["id"] == s_id:
                        target = f"chunk:{o}"
            derived.append({"id": d.get("id", ""), "source": d.get("source", ""),
                            "era": d.get("era", ""), "target": target})
    print(f"derived={len(derived)} resolved={sum(1 for d in derived if d['target'])}")

    # ---- base salience ----
    corro_atom = {}
    for c in concepts:
        pt = primary_term(c)
        corro_atom[c] = len(srcsets.get(pt, ())) if pt else 0
    corro_chunk = [0] * n_chunks
    for o in range(n_chunks):
        rt = rare_term[o]
        if rt:
            corro_chunk[o] = len(srcsets.get(rt, ()))

    # components: (cid, kind, source, era, base, dem1, dem2, dem3, corro)
    # corro is kept as its own column so cycle time can form the DYNAMIC
    # salience (corro + demand + contested) with the static IDF part of
    # base removed — v1 serving ranks on the dynamic signal only.
    comps = []
    for i, a in enumerate(atoms):
        c = a["concept"]
        corro_v = W_CORRO * log1p(corro_atom[c])
        base = W_ATOM_BASE + corro_v
        dem = concept_dem.get(c, [0, 0, 0])
        comps.append([a["id"], "atom", "websters-1913", "1913", base,
                      float(dem[0]), float(dem[1]), float(dem[2]), corro_v])
    for o in range(n_chunks):
        corro_v = W_CORRO * log1p(corro_chunk[o])
        base = (t1[o] + t2[o] + t3[o]) / W_CHUNK_WSUM + corro_v
        dem = chunk_dem.get(o, [0.0, 0.0, 0.0])
        comps.append([f"chunk:{o}", "chunk", srcs[ch_src[o]]["id"], srcs[ch_src[o]]["era"],
                      base, dem[0], dem[1], dem[2], corro_v])
    for d in derived:
        base = W_DERIVED_BASE + (W_DERIVED_REF if d["target"] else 0.0)
        comps.append([d["id"], "derived", d["source"], d["era"], base, 0.0, 0.0, 0.0, 0.0])

    # ---- links (undirected; stored once, from < to by component id) ----
    links = []         # (from, to, kind, weight)
    for c, rows in concepts.items():
        pt = primary_term(c)
        if not pt or pt not in head_top:
            continue
        rep = atoms[rows[0]]["id"]
        for sc, o in head_top[pt]:
            links.append((rep, f"chunk:{o}", "discusses", float(min(100, sc // 50))))
    for d in derived:
        if d["target"]:
            links.append((d["id"], d["target"], "derived-from", W_DERIVED_REF + 20.0))
    per_chunk = {}
    for (a, b), cnt in pair_counts.items():
        per_chunk.setdefault(a, []).append((cnt, b))
        per_chunk.setdefault(b, []).append((cnt, a))
    for o, lst in per_chunk.items():
        lst.sort(reverse=True)
        for cnt, other in lst[:6]:
            if o < other:
                links.append((f"chunk:{o}", f"chunk:{other}", "shares-rare-term",
                              float(min(80, 10 * cnt))))
    print(f"links={len(links)}")

    with open(os.path.join(STATE, "base.tsv"), "w", encoding="utf-8") as f:
        for c in comps:
            f.write("\t".join([c[0], c[1], c[2], c[3]] +
                              [f"{v:.3f}" for v in c[4:]]) + "\n")
    with open(os.path.join(STATE, "links.tsv"), "w", encoding="utf-8") as f:
        for a, b, kind, w in links:
            f.write(f"{a}\t{b}\t{kind}\t{w:.1f}\n")
    # term tranche cumulative demand, for atom primary-term demand at cycle time
    with open(os.path.join(STATE, "term_demand.json"), "w", encoding="utf-8") as f:
        json.dump({"concept_primary": {c: primary_term(c) for c in concepts},
                   "cum": {t: [sum(term_tr[j].get(t, 0) for j in range(k + 1)) for k in range(3)]
                           for t in demanded_terms}}, f)
    # postings for demanded terms, so `next` cycles can map NEW term demand
    # to chunks without rescanning the whole index (new terms are scanned
    # for on demand and merged in).
    with open(os.path.join(STATE, "dem_post.tsv"), "w", encoding="utf-8") as f:
        for t, (w, ords, freqs) in dem_post.items():
            f.write(t + "\t" + str(w) + "\t" +
                    ",".join(f"{ords[i]}:{freqs[i]}" for i in range(len(ords))) + "\n")
    # persistent demand state for continuous (`next`) cycles: tranche-3
    # cumulative demand + the byte offsets up to which the query logs have
    # been absorbed, so history is never double-counted.
    dst = {"cycle": 3,
           "concept_dem": {c: float(v[2]) for c, v in concept_dem.items() if v[2] > 0},
           "chunk_dem": {str(o): float(v[2]) for o, v in chunk_dem.items() if v[2] > 0},
           "log_offsets": {p: (os.path.getsize(p) if os.path.exists(p) else 0)
                           for p in (LOG1, LOG2)}}
    with open(os.path.join(STATE, "demand_state.json"), "w", encoding="utf-8") as f:
        json.dump(dst, f)
    manifest = {
        "oasis": "v1",
        "inputs": {
            "sources": len(srcs), "chunks": n_chunks, "atoms": len(atoms),
            "concepts": len(concepts), "derived": len(derived),
            "components": len(comps), "links": len(links),
            "log_atom_queries": len(aq), "log_search_queries": len(sq),
        },
        "weights": {"atom_base": W_ATOM_BASE, "corro": W_CORRO, "demand": W_DEMAND,
                    "contested": W_CONTESTED, "propagation": PROPAGATION,
                    "chunk_wsum_div": W_CHUNK_WSUM},
        "note": "Originals referenced by id; input hashes in INPUT-HASHES-BEFORE.txt. "
                "Oasis writes only under /srv/pandora-oasis/.",
    }
    with open(os.path.join(STATE, "oasis_manifest.json"), "w", encoding="utf-8") as f:
        json.dump(manifest, f, indent=1)
    write_state(comps, [c[4] for c in comps], [0] * len(comps), cycle=0,
                dyn=[c[8] for c in comps])
    ng = write_graph_salience({c[0]: (W_DEMAND * log1p(c[7]) if c[7] > 0 else 0.0)
                               for c in comps})
    print(f"graph salience written for {ng} chunks")
    print(f"components={len(comps)} build done (cycle 0 written)")


def write_state(comps, salience, contested, cycle, dyn=None, snapshot="full"):
    """Write components.tsv + serving salience files + a cycle snapshot.

    dyn (v1) is the dynamic salience: corroboration + demand + contested,
    with the static IDF part of base removed. Serving ranks passages on
    dyn, normalised within each query's candidate set.
    """
    order = sorted(range(len(comps)), key=lambda i: (-salience[i], comps[i][0]))
    pos = [0] * len(comps)
    for rank, i in enumerate(order):
        pos[i] = rank + 1
    nlinks = [0] * len(comps)
    idx = {c[0]: i for i, c in enumerate(comps)}
    lp = os.path.join(STATE, "links.tsv")
    if os.path.exists(lp):
        with open(lp, encoding="utf-8") as f:
            for line in f:
                p = line.rstrip("\n").split("\t")
                if len(p) >= 2:
                    if p[0] in idx:
                        nlinks[idx[p[0]]] += 1
                    if p[1] in idx:
                        nlinks[idx[p[1]]] += 1
    with open(os.path.join(STATE, "components.tsv"), "w", encoding="utf-8") as f:
        for i, c in enumerate(comps):
            f.write("\t".join([c[0], c[1], c[2], c[3], f"{salience[i]:.3f}",
                               f"{contested[i]}", str(nlinks[i]), str(pos[i])]) + "\n")
    with open(os.path.join(STATE, "chunk_salience.tsv"), "w", encoding="utf-8") as f:
        for i, c in enumerate(comps):
            if c[1] == "chunk":
                f.write(f"{c[0].split(':')[1]}\t{int(round(salience[i] * 1000))}\n")
    with open(os.path.join(STATE, "atom_salience.tsv"), "w", encoding="utf-8") as f:
        for i, c in enumerate(comps):
            if c[1] == "atom":
                f.write(f"{c[0]}\t{int(round(salience[i] * 1000))}\n")
    if dyn is not None:
        with open(os.path.join(STATE, "chunk_dyn_salience.tsv"), "w", encoding="utf-8") as f:
            for i, c in enumerate(comps):
                if c[1] == "chunk":
                    f.write(f"{c[0].split(':')[1]}\t{int(round(dyn[i] * 1000))}\n")
        with open(os.path.join(STATE, "atom_dyn_salience.tsv"), "w", encoding="utf-8") as f:
            for i, c in enumerate(comps):
                if c[1] == "atom":
                    f.write(f"{c[0]}\t{int(round(dyn[i] * 1000))}\n")
    if snapshot == "full":
        snap = os.path.join(CYCLES, f"components-{cycle}.tsv")
        with open(snap, "w", encoding="utf-8") as dst, open(os.path.join(STATE, "components.tsv"), encoding="utf-8") as srcf:
            dst.write(srcf.read())
    elif snapshot == "compact":
        with open(os.path.join(CYCLES, f"state-{cycle}.tsv"), "w", encoding="utf-8") as f:
            for i, c in enumerate(comps):
                d = dyn[i] if dyn is not None else 0.0
                f.write(f"{c[0]}\t{int(round(salience[i] * 1000))}\t{int(round(d * 1000))}\t{pos[i]}\n")
    return pos


def load_base():
    comps = []
    with open(os.path.join(STATE, "base.tsv"), encoding="utf-8") as f:
        for line in f:
            p = line.rstrip("\n").split("\t")
            vals = [float(x) for x in p[4:9]]
            while len(vals) < 5:      # tolerate a v0-format base.tsv
                vals.append(0.0)
            comps.append([p[0], p[1], p[2], p[3]] + vals)
    return comps


def load_prev_positions(cycle):
    prev = {}
    path = os.path.join(CYCLES, f"components-{cycle}.tsv")
    if os.path.exists(path):
        with open(path, encoding="utf-8") as f:
            for line in f:
                p = line.rstrip("\n").split("\t")
                if len(p) >= 8:
                    prev[p[0]] = int(p[7])
    return prev


# ---------------------------------------------------------------- recon ----

def recon():
    srcs, src_by_id = load_sources()
    ch_src = load_chunkmeta(src_by_id)
    atoms, concepts = load_atoms()
    # atom number sets per concept (union over senses; keep first sense w/ numbers)
    atom_nums = {}
    atom_excerpt = {}
    for c, rows in concepts.items():
        nums = set()
        for r in rows:
            ns = numbers_in(atoms[r]["meaning"])
            if ns and c not in atom_excerpt:
                atom_excerpt[c] = (atoms[r]["id"], atoms[r]["meaning"][:240])
            nums |= set(ns)
        if nums:
            atom_nums[c] = nums
    cand_terms = {}
    for c in atom_nums:
        pt = primary_term(c)
        if pt:
            cand_terms.setdefault(pt, []).append(c)
    print(f"recon: concepts with numeric claims={len(atom_nums)} candidate terms={len(cand_terms)}")
    # stream index for candidate terms (df<=3000)
    cand_chunks = {}   # concept -> {source idx -> [(ord, freq)]}
    needed_chunks = set()
    with open(os.path.join(DATA, "index.txt"), encoding="utf-8", errors="replace") as f:
        for line in f:
            if not line.startswith("TERM|"):
                continue
            parts = line.rstrip("\n").split("|", 2)
            if len(parts) < 3:
                continue
            term = parts[1]
            if term not in cand_terms:
                continue
            pairs = parts[2].split(",")
            if len(pairs) > 3000:
                continue
            for pair in pairs:
                o_s, fq_s = pair.split(":")
                o = int(o_s)
                needed_chunks.add(o)
                for c in cand_terms[term]:
                    cand_chunks.setdefault(c, {}).setdefault(ch_src[o], []).append((o, int(fq_s)))
    print(f"recon: candidate chunks={len(needed_chunks)}")
    # load needed chunk texts via blob offsets
    meta = {}
    with open(os.path.join(DATA, "chunkmeta.txt"), encoding="utf-8", errors="replace") as f:
        for line in f:
            if line.startswith("C|"):
                p = line.rstrip("\n").split("|")
                o = int(p[1])
                if o in needed_chunks:
                    meta[o] = (int(p[4]), int(p[5]))
    blob = open(os.path.join(DATA, "chunks.txt"), encoding="utf-8", errors="replace").read()
    texts = {o: blob[off:off + ln] for o, (off, ln) in meta.items()}
    del blob
    records = []
    n_concepts_with_evidence = 0
    for c, by_src in cand_chunks.items():
        pt = primary_term(c)
        if not pt:
            continue
        a_nums = atom_nums[c]
        recs_here = 0
        for s_idx, lst in by_src.items():
            ev = []    # (ord, numbers, excerpt)
            for o, _fq in lst:
                txt = texts.get(o, "")
                low = txt.lower()
                start = 0
                win_nums = set()
                excerpt = ""
                while True:
                    at = low.find(pt, start)
                    if at < 0:
                        break
                    w0 = max(0, at - 240)
                    w1 = min(len(txt), at + len(pt) + 240)
                    win = txt[w0:w1]
                    ns = set(numbers_in(win))
                    if ns:
                        win_nums |= ns
                        if not excerpt:
                            excerpt = " ".join(win.split())[:300]
                    start = at + len(pt)
                if win_nums and win_nums.isdisjoint(a_nums):
                    ev.append((o, sorted(win_nums), excerpt))
            if ev:
                recs_here += 1
                ev.sort(key=lambda x: -len(x[1]))
                ev = ev[:2]
                other_nums = sorted(set().union(*[set(e[1]) for e in ev]))
                # agreed: shared content tokens between atom meaning and excerpts
                a_toks = {}
                for r in concepts[c]:
                    for t in tokenise(atoms[r]["meaning"]):
                        if t not in STOP and t != pt:
                            a_toks[t] = a_toks.get(t, 0) + 1
                e_toks = {}
                for _o, _n, ex in ev:
                    for t in tokenise(ex):
                        if t not in STOP and t != pt:
                            e_toks[t] = e_toks.get(t, 0) + 1
                shared = sorted(set(a_toks) & set(e_toks),
                                key=lambda t: -e_toks[t])[:5]
                records.append({
                    "concept": c,
                    "state": "UNVERIFIED",
                    "atom": {"id": atom_excerpt[c][0], "source": "websters-1913",
                             "era": "1913", "numbers": sorted(a_nums),
                             "excerpt": atom_excerpt[c][1]},
                    "other": {"source": srcs[s_idx]["id"], "era": srcs[s_idx]["era"],
                              "chunks": [e[0] for e in ev], "numbers": other_nums,
                              "excerpts": [e[2] for e in ev]},
                    "agreed": shared,
                    "contested": {"atom_numbers": sorted(a_nums), "other_numbers": other_nums},
                    "evidence_chunks": len(lst),
                })
        if recs_here:
            n_concepts_with_evidence += 1
    records.sort(key=lambda r: (-r["evidence_chunks"], r["concept"]))
    total_candidates = len(records)
    records = records[:300]
    with open(os.path.join(STATE, "reconciliations.jsonl"), "w", encoding="utf-8") as f:
        for r in records:
            f.write(json.dumps(r, ensure_ascii=False) + "\n")
    # serving: concept -> other sources involved; pairs for contested flags
    by_concept = {}
    pairs = set()
    for r in records:
        by_concept.setdefault(r["concept"], set()).add(r["other"]["source"])
        pairs.add(r["atom"]["id"])
        for o in r["other"]["chunks"]:
            pairs.add(f"chunk:{o}")
    with open(os.path.join(STATE, "concept_recon.tsv"), "w", encoding="utf-8") as f:
        for c in sorted(by_concept):
            f.write(f"{c}\t{','.join(sorted(by_concept[c]))}\n")
    with open(os.path.join(STATE, "recon_pairs.tsv"), "w", encoding="utf-8") as f:
        for p in sorted(pairs):
            f.write(p + "\n")
    # hand-check sample: evenly spaced 20
    if records:
        step = max(1, len(records) // 20)
        sample = records[::step][:20]
        with open(os.path.join(OASIS, "recon-sample20.jsonl"), "w", encoding="utf-8") as f:
            for r in sample:
                f.write(json.dumps(r, ensure_ascii=False) + "\n")
    print(f"recon: candidate records={total_candidates} concepts_with_evidence={n_concepts_with_evidence} "
          f"written={len(records)} pairs={len(pairs)}")


# ---------------------------------------------------------------- cycle ----

def cycle(n):
    comps = load_base()
    idx = {c[0]: i for i, c in enumerate(comps)}
    # demand for cycle n: base columns 5..7 hold cumulative tranche demand
    sal = []
    for c in comps:
        dem = c[4 + n]  # columns: 4=base, 5..7 = tranche1..3 cumulative demand
        s = c[4] + (W_DEMAND * log1p(dem) if dem > 0 else 0.0)
        sal.append(s)
    # contested flags from cycle 2 on, if recon has run
    contested = [0] * len(comps)
    rp = os.path.join(STATE, "recon_pairs.tsv")
    if n >= 2 and os.path.exists(rp):
        with open(rp, encoding="utf-8") as f:
            for line in f:
                cid = line.strip()
                if cid in idx:
                    contested[idx[cid]] = 1
                    sal[idx[cid]] += W_CONTESTED
    # dynamic salience (v1): corro (column 8) + demand + contested — the
    # static IDF part of base is excluded, so what serving sees is purely
    # the living signal.
    dyn = []
    for i, c in enumerate(comps):
        dem = c[4 + n]
        d = c[8] + (W_DEMAND * log1p(dem) if dem > 0 else 0.0)
        if contested[i]:
            d += W_CONTESTED
        dyn.append(d)
    # one link-propagation step
    neigh = {}
    lp = os.path.join(STATE, "links.tsv")
    with open(lp, encoding="utf-8") as f:
        for line in f:
            p = line.rstrip("\n").split("\t")
            if len(p) < 2:
                continue
            a, b = p[0], p[1]
            if a in idx and b in idx:
                neigh.setdefault(a, []).append(b)
                neigh.setdefault(b, []).append(a)
    new_sal = sal[:]
    new_dyn = dyn[:]
    for cid, ns in neigh.items():
        i = idx[cid]
        mean = sum(sal[idx[x]] for x in ns) / len(ns)
        new_sal[i] = sal[i] + PROPAGATION * (mean - sal[i])
        dmean = sum(dyn[idx[x]] for x in ns) / len(ns)
        new_dyn[i] = dyn[i] + PROPAGATION * (dmean - dyn[i])
    sal = new_sal
    dyn = new_dyn
    prev = load_prev_positions(n - 1)
    pos = write_state(comps, sal, contested, cycle=n, dyn=dyn)
    # cycle log: movement stats + top gainers
    moved = 0
    big = 0
    gainers = []
    for i, c in enumerate(comps):
        old = prev.get(c[0])
        if old is not None:
            d = old - pos[i]
            if d != 0:
                moved += 1
            if abs(d) > 1000:
                big += 1
            gainers.append((d, c[0], old, pos[i], sal[i]))
    gainers.sort(reverse=True)
    s_sorted = sorted(sal)
    m = len(s_sorted)
    with open(os.path.join(CYCLES, f"cycle-{n}.log"), "w", encoding="utf-8") as f:
        f.write(f"OASIS CYCLE {n}\n")
        f.write(f"demand_tranches_absorbed={n} contested_active={'yes' if n >= 2 and os.path.exists(rp) else 'no'}\n")
        f.write(f"components={len(comps)} moved={moved} moved_gt1000={big}\n")
        f.write(f"salience min={s_sorted[0]:.2f} p50={s_sorted[m//2]:.2f} p95={s_sorted[int(m*0.95)]:.2f} max={s_sorted[-1]:.2f}\n")
        f.write("top position gainers (old -> new):\n")
        for d, cid, old, new, s in gainers[:10]:
            f.write(f"  {cid} {old} -> {new} (salience {s:.2f})\n")
        f.write("top position fallers:\n")
        for d, cid, old, new, s in gainers[-10:][::-1]:
            f.write(f"  {cid} {old} -> {new} (salience {s:.2f})\n")
    print(f"cycle {n}: moved={moved} moved_gt1000={big} log written")


def write_graph_salience(signal):
    """Mechanism 2 (v1 iteration 2): link-graph propagation of the DEMAND
    signal. signal maps component id -> demand signal (W_DEMAND*log1p(dem)).
    Each chunk's graph salience is the link-weighted mean of its
    neighbours' demand signals: a chunk earns serving salience by sitting
    in the graph vicinity of things actually asked about — including the
    dictionary's own discusses links from a demanded concept — rather than
    by its own terms happening to appear in the logs. Writes
    state/chunk_graph_salience.tsv (ord -> milli)."""
    neigh = {}
    with open(os.path.join(STATE, "links.tsv"), encoding="utf-8") as f:
        for line in f:
            p = line.rstrip("\n").split("\t")
            if len(p) < 4:
                continue
            a, b, w = p[0], p[1], float(p[3])
            neigh.setdefault(a, []).append((b, w))
            neigh.setdefault(b, []).append((a, w))
    n_written = 0
    with open(os.path.join(STATE, "chunk_graph_salience.tsv"), "w", encoding="utf-8") as f:
        for cid, lst in neigh.items():
            if not cid.startswith("chunk:"):
                continue
            tw = sum(w for _o, w in lst)
            if tw <= 0:
                continue
            g = sum(signal.get(o, 0.0) * w for o, w in lst) / tw
            if g > 0:
                f.write(f"{cid.split(':')[1]}\t{int(round(g * 1000))}\n")
                n_written += 1
    return n_written


# ------------------------------------------------------- continuous ----

DEMAND_DECAY = 0.9
SNAPSHOT_KEEP = 8


def _read_new_log_lines(path, offset):
    """Return (lines, new_offset) for complete lines appended since offset."""
    if not os.path.exists(path):
        return [], offset
    size = os.path.getsize(path)
    if size < offset:
        offset = 0
    with open(path, "rb") as f:
        f.seek(offset)
        data = f.read()
    cut = data.rfind(b"\n")
    if cut < 0:
        return [], offset
    text = data[:cut + 1].decode("utf-8", errors="replace")
    return text.splitlines(), offset + cut + 1


def _scan_postings(terms, n_chunks):
    """Stream index.txt once for the given terms -> {term: (w, [(ord, freq)])}."""
    out = {}
    want = set(terms)
    if not want:
        return out
    with open(os.path.join(DATA, "index.txt"), encoding="utf-8", errors="replace") as f:
        for line in f:
            if not line.startswith("TERM|"):
                continue
            parts = line.rstrip("\n").split("|", 2)
            if len(parts) < 3 or parts[1] not in want:
                continue
            pairs = parts[2].split(",")
            df = len(pairs)
            if df == 0 or df > DEMAND_DF_CAP:
                continue
            w = round(100.0 * math.log(1.0 + n_chunks / df))
            out[parts[1]] = (w, [(int(p.split(":")[0]), int(p.split(":")[1])) for p in pairs])
    return out


def cycle_next():
    """One continuous-motion cycle (v1) — AGGREGATE-ONLY SIGNALS.

    Privacy mechanism (Andrei's boundaries, 2026-12-29 20:32, binding):
    Oasis learns from anonymised retrieval signals only — never from the
    content of private conversations, and shared knowledge never absorbs
    private content (Pandora is the shared layer; Nodus holds private
    memory; the two never merge).

    1. AGGREGATE ACROSS SESSIONS: the only fields this cycle extracts
       from the query logs are, from the Pandora DB log — "ep" (endpoint)
       and "hits" (count); from the public log — "kind", "count" and
       "surface". Extraction is by targeted field patterns on the raw
       line: the query-text fields ("q" / "detail") and the client "ip"
       are NEVER deserialised, stored, logged or derived from. Counts
       accumulate into buckets keyed by (log, endpoint) across all
       sessions; no per-session trace is kept.
    2. NO IDENTIFIERS: no user identifier and no session identifier is
       read or retained anywhere in this pipeline or in the state it
       writes (demand_state.json holds bucket counts and byte offsets
       only).
    3. RARE-QUERY SUPPRESSION: a bucket may influence shared state only
       once it aggregates >= AGG_THRESHOLD independent retrieval events.
       Sub-threshold buckets are counted and reported in the cycle log
       as NUMBERS ONLY (bucket count, event count) — never content.
       The logs carry no per-component retrieved ids, so no compliant
       per-component demand signal exists: the demand term of salience
       is suppressed (zero) and dynamic salience is driven by
       corroboration + contested only.

    Legacy purge: demand derived from query TEXT by the pre-refinement
    build (concept_dem / chunk_dem in the old demand_state.json, plus
    state/term_demand.json and state/dem_post.tsv) is discarded on the
    first run of this code — counted, deleted, never rebuilt — and the
    aggregate buckets are rebuilt from the full logs in aggregate-only
    mode (offsets reset once, then incremental).

    Separation from training: this cycle is organisation only. It never
    triggers, feeds or configures any training run, and no training
    process consumes Oasis state as a training input.

    Bounded: the command exits — it runs on a schedule, not as a daemon.
    """
    comps = load_base()
    idx = {c[0]: i for i, c in enumerate(comps)}

    spath = os.path.join(STATE, "demand_state.json")
    dst = {}
    if os.path.exists(spath):
        with open(spath, encoding="utf-8") as f:
            dst = json.load(f)
    purged = 0
    purge_files = 0
    if dst.get("signal_format") == "aggregate-v2":
        buckets = {k: {"events": int(v["events"]), "hits": int(v["hits"])}
                   for k, v in dst.get("buckets", {}).items()}
        offsets = {p: int(dst.get("log_offsets", {}).get(p, 0)) for p in (LOG1, LOG2)}
        n = int(dst.get("cycle", 3))
    else:
        # legacy (text-derived) demand state: purge it, count only
        purged = len(dst.get("concept_dem", {})) + len(dst.get("chunk_dem", {}))
        for fn in ("term_demand.json", "dem_post.tsv"):
            p = os.path.join(STATE, fn)
            if os.path.exists(p):
                os.remove(p)
                purge_files += 1
        buckets = {}
        offsets = {LOG1: 0, LOG2: 0}   # rebuild aggregates from scratch
        n = int(dst.get("cycle", 3))

    # ---- absorb new log lines: aggregate counts only ----
    EP1 = re.compile(r'"ep"\s*:\s*"([^"]*)"')
    HITS1 = re.compile(r'"hits"\s*:\s*(\d+)')
    KIND2 = re.compile(r'"kind"\s*:\s*"([^"]*)"')
    SURF2 = re.compile(r'"surface"\s*:\s*"([^"]*)"')
    COUNT2 = re.compile(r'"count"\s*:\s*(\d+)')
    n_lines = 0
    n_unparsed = 0
    for path, kind in ((LOG1, 1), (LOG2, 2)):
        lines, offsets[path] = _read_new_log_lines(path, offsets[path])
        n_lines += len(lines)
        for line in lines:
            if kind == 1:
                m_ep = EP1.search(line)
                m_h = HITS1.search(line)
                if not m_ep or not m_h:
                    n_unparsed += 1
                    continue
                key = "db:" + m_ep.group(1)
                hits = int(m_h.group(1))
            else:
                m_k = KIND2.search(line)
                m_s = SURF2.search(line)
                m_c = COUNT2.search(line)
                if not m_k or not m_s or not m_c:
                    n_unparsed += 1
                    continue
                key = "pub:" + m_s.group(1) + ":" + m_k.group(1)
                hits = int(m_c.group(1))
            b = buckets.setdefault(key, {"events": 0, "hits": 0})
            b["events"] += 1
            b["hits"] += hits
    released = {k: v for k, v in buckets.items() if v["events"] >= AGG_THRESHOLD}
    suppressed = {k: v for k, v in buckets.items() if v["events"] < AGG_THRESHOLD}
    suppressed_events = sum(v["events"] for v in suppressed.values())
    released_events = sum(v["events"] for v in released.values())

    # ---- recompute salience + dynamic salience (demand suppressed) ----
    n += 1
    contested = [0] * len(comps)
    rp = os.path.join(STATE, "recon_pairs.tsv")
    if os.path.exists(rp):
        with open(rp, encoding="utf-8") as f:
            for line in f:
                cid = line.strip()
                if cid in idx:
                    contested[idx[cid]] = 1
    sal = []
    dyn = []
    for i, c in enumerate(comps):
        lift = W_CONTESTED if contested[i] else 0.0
        sal.append(c[4] + lift)
        dyn.append(c[8] + lift)
    neigh = {}
    with open(os.path.join(STATE, "links.tsv"), encoding="utf-8") as f:
        for line in f:
            p = line.rstrip("\n").split("\t")
            if len(p) < 2:
                continue
            a, b = p[0], p[1]
            if a in idx and b in idx:
                neigh.setdefault(a, []).append(b)
                neigh.setdefault(b, []).append(a)
    new_sal = sal[:]
    new_dyn = dyn[:]
    for cid, ns in neigh.items():
        i = idx[cid]
        mean = sum(sal[idx[x]] for x in ns) / len(ns)
        new_sal[i] = sal[i] + PROPAGATION * (mean - sal[i])
        dmean = sum(dyn[idx[x]] for x in ns) / len(ns)
        new_dyn[i] = dyn[i] + PROPAGATION * (dmean - dyn[i])
    sal, dyn = new_sal, new_dyn
    prev = {}
    comp_path = os.path.join(STATE, "components.tsv")
    if os.path.exists(comp_path):
        with open(comp_path, encoding="utf-8") as f:
            for line in f:
                p = line.rstrip("\n").split("\t")
                if len(p) >= 8:
                    prev[p[0]] = int(p[7])
    pos = write_state(comps, sal, contested, cycle=n, dyn=dyn, snapshot="compact")
    snaps = []
    for fn in os.listdir(CYCLES):
        if fn.startswith("state-") and fn.endswith(".tsv"):
            try:
                snaps.append((int(fn[6:-4]), fn))
            except ValueError:
                pass
    snaps.sort()
    for _num, fn in snaps[:-SNAPSHOT_KEEP]:
        os.remove(os.path.join(CYCLES, fn))
    moved = 0
    big = 0
    for i, c in enumerate(comps):
        old = prev.get(c[0])
        if old is not None:
            d = old - pos[i]
            if d != 0:
                moved += 1
            if abs(d) > 1000:
                big += 1
    with open(os.path.join(CYCLES, f"cycle-next-{n}.log"), "w", encoding="utf-8") as f:
        f.write(f"OASIS CYCLE next-{n} (continuous, aggregate-only signals)\n")
        f.write(f"new_log_lines={n_lines} unparsed_lines={n_unparsed}\n")
        f.write(f"signal_fields_consumed=db:[ep,hits] public:[kind,count,surface] "
                f"(query text and ip never deserialised)\n")
        f.write(f"buckets_total={len(buckets)} buckets_released={len(released)} "
                f"released_events={released_events} "
                f"buckets_suppressed={len(suppressed)} suppressed_events={suppressed_events} "
                f"threshold={AGG_THRESHOLD}\n")
        f.write("component_demand=suppressed (aggregate buckets carry no "
                "per-component signal; demand term is zero)\n")
        if purged or purge_files:
            f.write(f"legacy_text_derived_demand_purged: entries={purged} "
                    f"files_removed={purge_files}\n")
        f.write(f"components={len(comps)} moved={moved} moved_gt1000={big}\n")
    out = {"signal_format": "aggregate-v2", "threshold": AGG_THRESHOLD,
           "cycle": n, "buckets": buckets, "log_offsets": offsets,
           "suppressed": {"buckets": len(suppressed), "events": suppressed_events}}
    with open(spath, "w", encoding="utf-8") as f:
        json.dump(out, f)
    # graph salience now propagates the corroboration signal (the demand
    # signal it used pre-refinement was text-derived and is purged)
    sig = {}
    for c in comps:
        if c[8] > 0:
            sig[c[0]] = c[8]
    write_graph_salience(sig)
    print(f"cycle next-{n}: lines={n_lines} buckets={len(buckets)} "
          f"released={len(released)} suppressed={len(suppressed)} "
          f"moved={moved} moved_gt1000={big}")


def main():
    if len(sys.argv) < 2:
        print(__doc__)
        return
    cmd = sys.argv[1]
    if cmd == "build":
        build()
    elif cmd == "recon":
        recon()
    elif cmd == "cycle":
        cycle(int(sys.argv[2]))
    elif cmd == "next":
        cycle_next()
    elif cmd == "all":
        build()
        recon()
        for n in (1, 2, 3):
            cycle(n)
    else:
        print(f"unknown subcommand {cmd}")


if __name__ == "__main__":
    main()
