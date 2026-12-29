#!/usr/bin/env python3
"""oasis_claims.py — Pandora Oasis v1 reconciliation: real claim extraction.

Replaces the v0 number-set detector (hand-checked precision 0/20: Webster
sense numbers, Bible citations and book page/figure numbers made disjoint
number sets near a headword look like conflicts when they were not claims
at all). v1 extracts (subject, attribute, value) triples; a claim must be
an actual assertion:

  * EVENT-YEAR   a governing verb from a closed list (born, died, founded,
                 abolished, began, ended, discovered, ...) with the year
                 before or after it, "b. YYYY" / "d. YYYY", B.C. years
                 kept in their own value namespace ("-YYYY").
  * POPULATION   "N inhabitants" / "population of N" — N as digits or as
                 number words ("thirty thousand").
  * MEASURE      number (digits or words) + unit, with a dimension noun
                 in the same unit of text (length/height/depth/...).

Method v1.1 refinements, each learned from a named v1.0 failure:
  * the "(YYYY-YYYY)" life-range pattern was DROPPED: in dictionary
    entries the range usually belongs to a person named inside the entry
    (Hegel for "hegelian", Caird for "neo-hegelianism"), not the headword.
  * unit words themselves (mile, league, fathom, ...) are excluded as
    chunk-claim subjects: sentences containing them are usually about
    something else's size.
  * a chunk-side mention used as a modifier (immediately followed by a
    capitalised name, "the Jesuit Rotella") is not a subject mention.
  * chunk claims require a capitalised mention (proper subjects) unless
    the concept already carries an atom-side claim.

Exclusions are BY CONSTRUCTION: sense indices are bare small integers
with no governing verb and no unit; citations carry no listed verb;
page/figure/volume spans ("p. 123", "fig. 4", "vol. ii") are stripped
before extraction; values must be 4-digit years or unit/inhabitant-bound
numbers.

Subjects: Webster concepts. Atom claims come from the concept's own
meaning. Chunk claims require the concept's headword in the SAME sentence
as the assertion, and the sentence is skipped when it mentions more than
one candidate subject (ambiguity guard). A reconciliation record exists
when claims from >= 2 distinct sources disagree on the value of the same
(subject, attribute) — Webster vs book or book vs book. Records are
first-class state (positions with provenance + era + verbatim excerpt,
agreed attributes, contested attribute) and stay UNVERIFIED; the
extraction method's hand-checked precision is recorded beside them.

Writes (into /srv/pandora-oasis/state/): claims.jsonl, reconciliations.jsonl,
concept_recon.tsv, recon_pairs.tsv, claims_manifest.json. The v0 recon
outputs are preserved as reconciliations-v0.jsonl etc. on first run.
Originals are read, never written.

Usage: python3 tools/oasis_claims.py [--sample N]
"""

import json
import os
import re
import sys
from array import array

DATA = "/srv/pandora-db/data"
ATOMS = "/srv/pandora-db/staging/atoms.txt"
OASIS = "/srv/pandora-oasis"
STATE = os.path.join(OASIS, "state")
METHOD = "sav-triples-v1.1"

YEAR = r"(1[0-9]{3})"
EVENT_VERBS = {
    "born": "born", "died": "died", "founded": "founded", "established": "established",
    "abolished": "abolished", "began": "began", "commenced": "began",
    "ended": "ended", "discovered": "discovered", "invented": "invented",
    "built": "built", "erected": "built", "published": "published",
    "crowned": "crowned", "ascended": "ascended", "opened": "opened",
    "completed": "completed", "destroyed": "destroyed", "settled": "settled",
    "written": "written", "introduced": "introduced", "conquered": "conquered",
    "assassinated": "died", "reigned": "reigned",
}
_VERBS = "|".join(sorted(EVENT_VERBS, key=len, reverse=True))
VERB_AFTER_RE = re.compile(r"\b(" + _VERBS + r")\b[^.;:]{0,60}?\bin\s+(?:the\s+year\s+)?" + YEAR + r"\b", re.I)
VERB_BEFORE_RE = re.compile(r"\bin\s+(?:the\s+year\s+)?" + YEAR + r"\b[^.;:]{0,60}?\b(" + _VERBS + r")\b", re.I)
BD_RE = re.compile(r"\b([bd])\.\s*" + YEAR + r"\b")
BC_TAIL = re.compile(r"\s*B\.\s?C\.?", re.I)

ONES = {"one": 1, "two": 2, "three": 3, "four": 4, "five": 5, "six": 6, "seven": 7,
        "eight": 8, "nine": 9, "ten": 10, "eleven": 11, "twelve": 12, "thirteen": 13,
        "fourteen": 14, "fifteen": 15, "sixteen": 16, "seventeen": 17, "eighteen": 18,
        "nineteen": 19, "twenty": 20, "thirty": 30, "forty": 40, "fifty": 50,
        "sixty": 60, "seventy": 70, "eighty": 80, "ninety": 90}
NUMWORD = (r"(?:(?:one|two|three|four|five|six|seven|eight|nine|ten|eleven|twelve|"
           r"thirteen|fourteen|fifteen|sixteen|seventeen|eighteen|nineteen|twenty|"
           r"thirty|forty|fifty|sixty|seventy|eighty|ninety|hundred|thousand|million|and)"
           r"[-\s]+)*(?:one|two|three|four|five|six|seven|eight|nine|ten|eleven|twelve|"
           r"thirteen|fourteen|fifteen|sixteen|seventeen|eighteen|nineteen|twenty|"
           r"thirty|forty|fifty|sixty|seventy|eighty|ninety)")
NUMTOKEN = r"(\d{1,3}(?:,\d{3})+(?:\.\d+)?|\d+\.\d+|\d+|" + NUMWORD + r")"
POP_RE = re.compile(r"\b" + NUMTOKEN + r"\s+inhabitants\b", re.I)
POP2_RE = re.compile(r"\bpopulation\s+(?:of|was|is|at)\s+" + NUMTOKEN + r"\b", re.I)
UNITS = {"miles": "miles", "mile": "miles", "feet": "feet", "foot": "feet",
         "inches": "inches", "inch": "inches", "yards": "yards", "yard": "yards",
         "metres": "metres", "meters": "metres", "kilometres": "kilometres",
         "kilometers": "kilometres", "pounds": "pounds", "tons": "tons",
         "degrees": "degrees", "acres": "acres", "fathoms": "fathoms",
         "leagues": "leagues"}
DIM_NOUNS = {"length": "length", "long": "length", "height": "height", "high": "height",
             "depth": "depth", "deep": "depth", "width": "width", "wide": "width",
             "distance": "distance", "diameter": "diameter",
             "circumference": "circumference", "elevation": "elevation"}
MEASURE_RE = re.compile(r"\b" + NUMTOKEN + r"\s+(" + "|".join(sorted(UNITS, key=len, reverse=True)) + r")\b", re.I)
DIM_RE = re.compile(r"\b(" + "|".join(sorted(DIM_NOUNS, key=len, reverse=True)) + r")\b", re.I)
STRIP_RE = re.compile(r"\b(?:pp?\.|fig\.|figs\.|page|vol\.|chap\.|no\.|pl\.|bk\.)\s*\d+", re.I)
BRACKET_RE = re.compile(r"\[[^\]]{0,120}\]")
SENT_SPLIT = re.compile(r"(?<=[.!?])\s+(?=[A-Z0-9\"'(])")
UNIT_SUBJECTS = set(UNITS) | {"fathom", "kilometre", "kilometer", "metre", "meter"}


def tokenise(q):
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


def primary_term(concept):
    toks = tokenise(concept.replace("-", " "))
    if not toks:
        return None
    return max(toks, key=len)


def parse_number(tok):
    tok = tok.strip().lower()
    if re.fullmatch(r"[\d,]+(?:\.\d+)?", tok):
        v = float(tok.replace(",", ""))
        return str(int(v)) if v == int(v) else str(v)
    words = [w for w in re.split(r"[-\s]+", tok) if w and w != "and"]
    total, cur = 0, 0
    try:
        for w in words:
            if w in ONES:
                cur += ONES[w]
            elif w == "hundred":
                cur = max(cur, 1) * 100
            elif w == "thousand":
                total += max(cur, 1) * 1000
                cur = 0
            elif w == "million":
                total += max(cur, 1) * 1000000
                cur = 0
            else:
                return None
    except Exception:
        return None
    v = total + cur
    return str(v) if v > 0 else None


def clean(text):
    text = BRACKET_RE.sub(" ", text)
    text = STRIP_RE.sub(" ", text)
    return text


def _year_value(text, m, group_idx):
    y = m.group(group_idx)
    if BC_TAIL.match(text[m.end():m.end() + 6]):
        return "-" + y
    return y


def extract(text):
    """Yield (attribute, value) assertions found in one unit of text."""
    text = clean(text)
    out = []
    for m in VERB_AFTER_RE.finditer(text):
        out.append((EVENT_VERBS[m.group(1).lower()], _year_value(text, m, 2)))
    for m in VERB_BEFORE_RE.finditer(text):
        out.append((EVENT_VERBS[m.group(2).lower()], _year_value(text, m, 1)))
    for m in BD_RE.finditer(text):
        out.append(("born" if m.group(1).lower() == "b" else "died", m.group(2)))
    for rx in (POP_RE, POP2_RE):
        for m in rx.finditer(text):
            v = parse_number(m.group(1))
            if v is not None:
                out.append(("inhabitants", v))
    dims = DIM_RE.findall(text)
    if dims:
        attr = DIM_NOUNS[dims[0].lower()]
        for m in MEASURE_RE.finditer(text):
            v = parse_number(m.group(1))
            if v is not None:
                out.append((attr + "-" + UNITS[m.group(2).lower()], v))
    seen = set()
    res = []
    for a, v in out:
        if (a, v) not in seen:
            seen.add((a, v))
            res.append((a, v))
    return res


def sentences(text):
    text = clean(text)
    parts = []
    for para in text.replace("\n", " ").split("  "):
        for s in SENT_SPLIT.split(para):
            s = " ".join(s.split())
            if len(s) >= 12:
                parts.append(s)
    return parts


def atom_units(meaning):
    units = re.split(r";\s*|\s\d+\.\s", meaning)
    return [u.strip() for u in units if len(u.strip()) >= 8]


def load_sources():
    srcs, by_id = [], {}
    with open(os.path.join(DATA, "sources.txt"), encoding="utf-8", errors="replace") as f:
        for line in f:
            if line.startswith("SRC|"):
                p = line.rstrip("\n").split("|")
                by_id[p[1]] = len(srcs)
                srcs.append({"id": p[1], "era": p[4]})
    return srcs, by_id


def load_chunkmeta(src_by_id):
    ch_src = array("i")
    meta = {}
    with open(os.path.join(DATA, "chunkmeta.txt"), encoding="utf-8", errors="replace") as f:
        for line in f:
            if line.startswith("C|"):
                p = line.rstrip("\n").split("|")
                ch_src.append(src_by_id[p[2]])
                meta[int(p[1])] = (int(p[4]), int(p[5]))
    return ch_src, meta


def load_atoms():
    atoms, concepts = [], {}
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
                          "meaning": kv.get("meaning", "")})
            concepts.setdefault(kv.get("concept", ""), []).append(row)
    return atoms, concepts


def main():
    sample_n = 40
    if "--sample" in sys.argv:
        sample_n = int(sys.argv[sys.argv.index("--sample") + 1])
    srcs, src_by_id = load_sources()
    ch_src, meta = load_chunkmeta(src_by_id)
    atoms, concepts = load_atoms()
    print(f"sources={len(srcs)} chunks={len(ch_src)} atoms={len(atoms)} concepts={len(concepts)}")

    claims = []

    # ---- atom-side claims (subject = the headword, by construction) ----
    atom_claim_subjects = set()
    for a in atoms:
        for unit in atom_units(a["meaning"]):
            for attr, val in extract(unit):
                claims.append({"subject": a["concept"], "attribute": attr, "value": val,
                               "source": "websters-1913", "era": "1913",
                               "ref": a["id"], "excerpt": " ".join(unit.split())[:280]})
                atom_claim_subjects.add(a["concept"])
    print(f"atom claims={len(claims)} subjects={len(atom_claim_subjects)}")

    # ---- chunk-side claims: candidate subjects via primary-term postings ----
    cand_terms = {}
    for c in concepts:
        if c in UNIT_SUBJECTS:
            continue
        pt = primary_term(c)
        if pt:
            cand_terms.setdefault(pt, []).append(c)
    df_cap = 3000
    while True:
        needed_chunks = {}
        npairs = 0
        with open(os.path.join(DATA, "index.txt"), encoding="utf-8", errors="replace") as f:
            for line in f:
                if not line.startswith("TERM|"):
                    continue
                parts = line.rstrip("\n").split("|", 2)
                if len(parts) < 3 or parts[1] not in cand_terms:
                    continue
                pairs = parts[2].split(",")
                if len(pairs) > df_cap:
                    continue
                for pair in pairs:
                    o = int(pair.split(":")[0])
                    needed_chunks.setdefault(o, []).extend(cand_terms[parts[1]])
                    npairs += 1
        print(f"df_cap={df_cap} candidate chunks={len(needed_chunks)} pairs={npairs}")
        if npairs <= 3000000 or df_cap <= 600:
            break
        df_cap = 1200 if df_cap == 3000 else 600
    blob = open(os.path.join(DATA, "chunks.txt"), encoding="utf-8", errors="replace").read()
    texts = {o: blob[off:off + ln] for o, (off, ln) in meta.items() if o in needed_chunks}
    del blob
    mention_cache = {}

    def mention_pat(c):
        if c not in mention_cache:
            forms = {c, c.replace("-", " "), c.replace(" ", "-")}
            mention_cache[c] = re.compile(
                r"\b(?:" + "|".join(re.escape(x) for x in forms if x) + r")\b", re.I)
        return mention_cache[c]

    n_chunk_claims = 0
    for o, cand_concepts in needed_chunks.items():
        txt = texts.get(o, "")
        if not txt:
            continue
        cand = sorted(set(cand_concepts))
        for sent in sentences(txt):
            mentioned = []
            for c in cand:
                m = mention_pat(c).search(sent)
                if not m:
                    continue
                # modifier guard: mention directly followed by a
                # capitalised name reads as an adjective ("Jesuit Rotella")
                tail = sent[m.end():].lstrip(" ,;:")
                nxt = tail.split(" ", 1)[0] if tail else ""
                if nxt and nxt[0].isupper() and nxt.isalpha() and len(nxt) > 1:
                    continue
                capitalised = m.group(0)[0].isupper()
                if capitalised or c in atom_claim_subjects:
                    mentioned.append(c)
            if len(mentioned) != 1:
                continue    # zero or ambiguous subject: no claim
            subj = mentioned[0]
            for attr, val in extract(sent):
                claims.append({"subject": subj, "attribute": attr, "value": val,
                               "source": srcs[ch_src[o]]["id"], "era": srcs[ch_src[o]]["era"],
                               "ref": f"chunk:{o}", "excerpt": sent[:280]})
                n_chunk_claims += 1
    print(f"chunk claims={n_chunk_claims} total claims={len(claims)}")

    with open(os.path.join(STATE, "claims.jsonl"), "w", encoding="utf-8") as f:
        for cl in claims:
            f.write(json.dumps(cl, ensure_ascii=False) + "\n")

    # ---- reconcile ----
    by_key = {}
    for cl in claims:
        by_key.setdefault((cl["subject"], cl["attribute"]), []).append(cl)
    by_subject_attr = {}
    for (subj, attr), lst in by_key.items():
        by_subject_attr.setdefault(subj, {})[attr] = lst
    records = []
    for subj, attrs in by_subject_attr.items():
        agreed = []
        for attr, lst in attrs.items():
            vals = {c["value"] for c in lst}
            srcset = {c["source"] for c in lst}
            if len(vals) == 1 and len(srcset) >= 2:
                agreed.append(attr)
        for attr, lst in attrs.items():
            vals = {c["value"] for c in lst}
            srcset = {c["source"] for c in lst}
            if len(vals) >= 2 and len(srcset) >= 2:
                pos = {}
                for c in lst:
                    pos.setdefault((c["source"], c["value"]), c)
                positions = [{"source": c["source"], "era": c["era"], "value": c["value"],
                              "ref": c["ref"], "excerpt": c["excerpt"]}
                             for c in sorted(pos.values(), key=lambda c: (c["source"], c["value"]))]
                records.append({"concept": subj, "attribute": attr,
                                "state": "UNVERIFIED", "method": METHOD,
                                "positions": positions,
                                "agreed": agreed,
                                "contested": {"attribute": attr, "values": sorted(vals)},
                                "evidence_claims": len(lst)})
    records.sort(key=lambda r: (-len(r["positions"]), -r["evidence_claims"], r["concept"]))
    total_records = len(records)
    kept = records[:300]
    print(f"reconciliation records={total_records} kept={len(kept)}")

    for old, bak in (("reconciliations.jsonl", "reconciliations-v0.jsonl"),
                     ("recon_pairs.tsv", "recon_pairs-v0.tsv"),
                     ("concept_recon.tsv", "concept_recon-v0.tsv")):
        op = os.path.join(STATE, old)
        bp = os.path.join(STATE, bak)
        if os.path.exists(op) and not os.path.exists(bp):
            with open(op, encoding="utf-8") as srcf, open(bp, "w", encoding="utf-8") as dst:
                dst.write(srcf.read())
    with open(os.path.join(STATE, "reconciliations.jsonl"), "w", encoding="utf-8") as f:
        for r in kept:
            f.write(json.dumps(r, ensure_ascii=False) + "\n")
    by_concept = {}
    pairs = set()
    for r in kept:
        srcset = {p["source"] for p in r["positions"]}
        by_concept.setdefault(r["concept"], set()).update(s for s in srcset if s != "websters-1913")
        for p in r["positions"]:
            pairs.add(p["ref"])
    with open(os.path.join(STATE, "concept_recon.tsv"), "w", encoding="utf-8") as f:
        for c in sorted(by_concept):
            f.write(f"{c}\t{','.join(sorted(by_concept[c]))}\n")
    with open(os.path.join(STATE, "recon_pairs.tsv"), "w", encoding="utf-8") as f:
        for p in sorted(pairs):
            f.write(p + "\n")
    if kept:
        step = max(1, len(kept) // sample_n)
        sample = kept[::step][:sample_n]
        with open(os.path.join(OASIS, "recon-v1-sample.jsonl"), "w", encoding="utf-8") as f:
            for r in sample:
                f.write(json.dumps(r, ensure_ascii=False) + "\n")
        print(f"hand-check sample={len(sample)} -> /srv/pandora-oasis/recon-v1-sample.jsonl")
    manifest = {"method": METHOD, "claims": len(claims),
                "atom_claims": len(claims) - n_chunk_claims,
                "chunk_claims": n_chunk_claims,
                "subjects_with_atom_claims": len(atom_claim_subjects),
                "records_total": total_records, "records_kept": len(kept),
                "precision": None,
                "note": "precision is filled in after the hand-check; records stay "
                        "UNVERIFIED regardless — precision describes the detector, "
                        "it does not verify individual records."}
    with open(os.path.join(STATE, "claims_manifest.json"), "w", encoding="utf-8") as f:
        json.dump(manifest, f, indent=1)
    print("done")


if __name__ == "__main__":
    main()
