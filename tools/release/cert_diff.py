#!/usr/bin/env python3
"""tools/release/cert_diff.py — certification-side structure diff.

CERTIFICATION.md's mandatory pre-run gate: before the first certification
run on a candidate, the candidate's training material must be diffed
against the sealed certification forms. A structural collision
invalidates the affected form (it is replaced from a new generator
version and re-sealed — never quietly edited). Skipping this check
voids the certification.

This is the certification-side entry point (the ACE track's ace_diff.py
guards training batches; this tool guards the candidate as a whole,
immediately before a certification attempt):

  * STRUCTURE collisions — a candidate structure id equal to a form's
    `structure` tag (exact, and family-level: candidate family ==
    cert family with a colliding variant stem).
  * SHAPE collisions — a candidate question whose abstracted shape
    signature (digits -> #, names -> @, punctuation stripped — the
    ace_diff signature, imported unchanged) equals a form question's
    signature. Same shape wearing different numbers is a collision.

Candidate material: any mix of
  --candidate-dir DIR   scanned recursively for 7-field ACE item TSVs
                        (*.tsv / *.txt in the house V2Item format)
  --structures FILE     plain list of extra structure ids, one per line

Also diffs against the genqual battery shapes when --genqual-dir is
given (CERTIFICATION.md names them in the same gate).

Exit 0 = clean (certification may proceed). Exit 1 = collision (the
affected form is invalidated; do not run certification until it is
replaced and re-sealed). Exit 2 = usage/input error.

Usage:
  cert_diff.py --candidate-dir /root/cordon-diagnosis/runs/atomic/mixes \
               [--structures extra-structures.txt] [--genqual-dir DIR]
"""
import argparse, json, re, sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "ace"))
from ace_diff import signature, harvest_names  # noqa: E402  (proven machinery, unchanged)
from ace_gen import load_tsv  # noqa: E402

CERT_DIR = Path(__file__).resolve().parents[1] / "certification" / "forms"


def cert_items():
    items = []
    for form in ("A", "B", "C"):
        p = CERT_DIR / f"form-{form}.jsonl"
        for line in p.read_text(encoding="utf-8").splitlines():
            if not line.strip():
                continue
            it = json.loads(line)
            prompt = it["prompt"]
            q = prompt[len("User: "):]
            if q.endswith("\nAssistant: "):
                q = q[: -len("\nAssistant: ")]
            items.append({"form": form, "id": it["id"], "family": it["family"],
                          "structure": it["structure"], "question": q})
    return items


def candidate_items(dirs):
    items, bad = [], []
    for d in dirs:
        for p in sorted(Path(d).rglob("*")):
            if p.suffix not in (".tsv", ".txt") or not p.is_file():
                continue
            try:
                for it in load_tsv(str(p)):
                    it = dict(it)
                    it["source"] = str(p)
                    items.append(it)
            except Exception:
                bad.append(str(p))
    return items, bad


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--candidate-dir", action="append", default=[])
    ap.add_argument("--structures", default="")
    ap.add_argument("--genqual-dir", default="")
    a = ap.parse_args()
    if not a.candidate_dir and not a.structures:
        print("error: give --candidate-dir and/or --structures", file=sys.stderr)
        return 2

    cert = cert_items()
    cand, bad = candidate_items(a.candidate_dir)
    extra_structures = set()
    if a.structures:
        extra_structures = {ln.strip() for ln in Path(a.structures).read_text().splitlines() if ln.strip()}

    genqual = []
    if a.genqual_dir:
        g, _ = candidate_items([a.genqual_dir])
        genqual = g

    # Symmetric name harvest across BOTH corpora (ace_diff discipline).
    names = harvest_names([c["question"] for c in cert]
                          + [c["question"] for c in cand]
                          + [g["question"] for g in genqual])

    cert_struct = {}
    for c in cert:
        cert_struct.setdefault(c["structure"], []).append(c)
    cert_families = {c["family"] for c in cert}
    cert_sigs = {}
    for c in cert:
        cert_sigs.setdefault(signature(c["question"], names), []).append(c)
    gq_sigs = {}
    for g in genqual:
        gq_sigs.setdefault(signature(g["question"], names), []).append(g)

    collisions = []
    cand_struct = {c["structure"] for c in cand} | extra_structures
    for s in sorted(cand_struct):
        if s in cert_struct:
            collisions.append(f"STRUCTURE {s}: candidate structure id equals a sealed form tag "
                              f"({len(cert_struct[s])} items, form {cert_struct[s][0]['form']})")
        fam = s.split(".")[0].split("_l")[0]
        if fam in cert_families and s not in cert_struct:
            collisions.append(f"FAMILY {s}: candidate family '{fam}' shares a name with a cert family "
                              f"(structure ids differ — human review required before certification)")

    seen_shape = 0
    for c in cand:
        sig = signature(c["question"], names)
        if sig in cert_sigs:
            hit = cert_sigs[sig][0]
            collisions.append(f"SHAPE candidate {c['structure']} ({c.get('source', '?')}) == "
                              f"form {hit['form']} item {hit['id']} ({hit['structure']})")
            seen_shape += 1
        elif sig in gq_sigs:
            collisions.append(f"SHAPE candidate {c['structure']} == genqual battery shape")
            seen_shape += 1

    print(f"cert forms: {len(cert)} items, {len(cert_struct)} structure tags, "
          f"{len(cert_families)} families, {len(cert_sigs)} distinct shapes")
    print(f"candidate: {len(cand)} items, {len(cand_struct)} structure ids"
          + (f", genqual shapes {len(gq_sigs)}" if genqual else ", genqual not provided"))
    if bad:
        print(f"note: {len(bad)} candidate files were not house-format item TSVs and were skipped:")
        for b in bad[:10]:
            print(f"  skipped: {b}")
    if collisions:
        print(f"\nCOLLISIONS: {len(collisions)}")
        for c in collisions[:50]:
            print(f"  {c}")
        print("\nVERDICT: FAIL — certification must not run; the affected form(s) are "
              "invalidated per CERTIFICATION.md and must be replaced + re-sealed.")
        return 1
    print("\nVERDICT: CLEAN — no structure or shape collision; certification may proceed.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
