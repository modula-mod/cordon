#!/usr/bin/env python3
"""tools/ace/ace_diff.py — ACE contamination diff (absolute discipline).

Before any ACE-generated batch may be trained on, its structures and
question SHAPES are diffed against the sealed material:
  * the V2 gate sets (probe200 / var200 / abst100, V2Item TSV), and
  * the three sealed certification forms (form-A/B/C.jsonl).
A structural collision (same structure id, or same abstracted question
shape) invalidates the batch: exit 1, collisions printed.

Shape signature: question text lowercased, digit runs -> '#', name tokens
(harvested capitalised mid-sentence tokens from BOTH corpora, so the same
abstraction is applied symmetrically) -> '@', punctuation stripped,
whitespace collapsed. Two questions with the same signature are the same
shape wearing different numbers/names.

Also checks exact (kind, params) overlap between two candidate files
(e.g. a training mix and the probe set of the same loop iteration must be
value-disjoint).

Usage:
  ace_diff.py --gate-dir DIR --cert-dir DIR --candidate mix.tsv \
              [--also probes.tsv] [--curriculum curriculum.txt]
Exit 0 = clean. Exit 1 = collision (batch invalid).
"""
import argparse, json, re, sys
sys.path.insert(0, __file__.rsplit("/", 1)[0])
from ace_gen import load_tsv, unesc

def harvest_names(questions):
    names = set()
    for q in questions:
        toks = q.replace("\n", " ").split(" ")
        for i, t in enumerate(toks):
            w = t.strip(".,?%:;\"'")
            if i > 0 and w[:1].isupper() and w.isalpha() and len(w) > 1:
                names.add(w.lower())
    return names

def signature(question, names):
    s = question.lower()
    s = re.sub(r"\d+", "#", s)
    out = []
    for tok in re.split(r"\s+", s):
        w = tok.strip(".,?%:;\"'()")
        if w in names:
            out.append("@")
        else:
            out.append(w)
    return " ".join(out)

def gate_items(gate_dir):
    items = []
    for fn in ("probe200.txt", "var200.txt", "abst100.txt"):
        items.extend(load_tsv(gate_dir.rstrip("/") + "/" + fn))
    return items

def cert_items(cert_dir):
    items = []
    for form in ("A", "B", "C"):
        path = cert_dir.rstrip("/") + "/form-%s.jsonl" % form
        with open(path, encoding="utf-8") as f:
            for line in f:
                if not line.strip():
                    continue
                d = json.loads(line)
                q = d["prompt"]
                assert q.startswith("User: ") and q.endswith("\nAssistant: ")
                items.append(dict(kind=d["family"], structure=d["structure"],
                                  question=q[6:-len("\nAssistant: ")],
                                  params=""))
    return items

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--gate-dir", required=True)
    ap.add_argument("--cert-dir", required=True)
    ap.add_argument("--candidate", required=True)
    ap.add_argument("--also", default="")
    ap.add_argument("--curriculum", default="")
    args = ap.parse_args()

    sealed = gate_items(args.gate_dir) + cert_items(args.cert_dir)
    cand = load_tsv(args.candidate)
    also = load_tsv(args.also) if args.also else []

    all_q = [it["question"] for it in sealed + cand + also]
    names = harvest_names(all_q)

    sealed_struct = {}
    sealed_sig = {}
    for it in sealed:
        sealed_struct.setdefault(it["structure"], it["kind"])
        sealed_sig.setdefault(signature(it["question"], names), it["structure"])

    fail = 0
    for tag, batch in (("candidate", cand), ("also", also)):
        for it in batch:
            if it["structure"] in sealed_struct:
                print("STRUCTURE COLLISION [%s] %s (sealed kind %s)"
                      % (tag, it["structure"], sealed_struct[it["structure"]]))
                fail += 1
            sig = signature(it["question"], names)
            if sig in sealed_sig:
                print("SHAPE COLLISION [%s] %s ~ sealed %s :: %s"
                      % (tag, it["structure"], sealed_sig[sig], it["question"][:90]))
                fail += 1
    if also:
        keys = set((it["kind"], it["params"].split(";")[0]) for it in cand)
        for it in also:
            if (it["kind"], it["params"].split(";")[0]) in keys:
                print("VALUE OVERLAP candidate/also: %s %s" % (it["kind"], it["params"]))
                fail += 1
    info = ""
    if args.curriculum:
        cur = load_tsv(args.curriculum)
        cur_struct = set(it["structure"] for it in cur)
        shared = set(it["structure"] for it in cand) & cur_struct
        info = " (info: %d candidate structures also in v2 training curriculum)" % len(shared)
    print("diff: sealed=%d candidate=%d also=%d collisions=%d%s"
          % (len(sealed), len(cand), len(also), fail, info))
    return 1 if fail else 0

if __name__ == "__main__":
    sys.exit(main())
