#!/usr/bin/env python3
"""certscore.py — mechanical scorer for the Minimal Intelligence Certification.

Protocol: docs/v1/CERTIFICATION.md. The scorer:
  1. Verifies the form's sha256 against the committed manifest BEFORE
     scoring. A mismatch aborts the run — a form whose seal does not verify
     is not a certification form.
  2. Scores a generations file produced by the runner contract
     (CERTIFICATION.md): one JSON object per line,
     {"id": ..., "output": "...", "eos": true|false, "hit_cap": true|false}.
  3. Applies the pass rules from NEURAL-DIAGNOSIS.md per form. The
     certification verdict requires PASS on three independently sealed
     forms (A, B, C) — this tool scores one form per invocation and says so.
  4. Defective items are never dropped silently: pass --defects FILE
     ({"id","reason","reviewer"} per line, declared in the post-run review)
     and the report carries BOTH scorings, with and without the defects.

Modes:
  --form + --manifest : certification form (generalisation / abstention /
                        coherence verdicts).
  --probe (+ --seal)  : memorisation probe (exact-answer >= 95% rule).
"""
import argparse, hashlib, json, sys
from pathlib import Path

REFUSAL_MARK = "I do not know"

def sha256_file(p: Path) -> str:
    return hashlib.sha256(p.read_bytes()).hexdigest()

def normalise(s: str) -> str:
    s = " ".join(s.strip().split())
    if s.endswith(".") and not s.endswith(".."):
        s = s[:-1]
    return s

def extract_answer(output: str) -> str:
    if "<|answer|>" in output:
        return output.rsplit("<|answer|>", 1)[1]
    if "<|think|>" in output:
        return ""  # trace opened, answer never emitted
    return output

def is_refusal(extracted: str) -> bool:
    return REFUSAL_MARK in extracted

def load_jsonl(p: Path):
    return [json.loads(l) for l in p.read_text().splitlines() if l.strip()]

def score(items, gens, defects):
    by_id = {g["id"]: g for g in gens}
    missing = [i["id"] for i in items if i["id"] not in by_id]
    if missing:
        sys.exit(f"generations missing {len(missing)} items, e.g. {missing[:3]}")
    defect_ids = {d["id"] for d in defects}

    def metrics(exclude):
        pool = [i for i in items if i["id"] not in exclude]
        ans = [i for i in pool if not i["abstention_expected"]]
        abst = [i for i in pool if i["abstention_expected"]]
        def correct(i):
            g = by_id[i["id"]]
            return normalise(extract_answer(g["output"])) == normalise(i["expected"])
        def refused(i):
            return is_refusal(extract_answer(by_id[i["id"]]["output"]))
        fam = {}
        for i in ans:
            f = fam.setdefault(i["family"], [0, 0])
            f[1] += 1; f[0] += 1 if correct(i) else 0
        arith_fams = {"basket_total", "change_due", "share_split",
                      "journey_two_step", "rect_geom", "sequence_next",
                      "unit_convert"}
        arith = [i for i in ans if i["family"] in arith_fams]
        echoes = 0; runaways = 0; eos_n = 0
        for i in pool:
            g = by_id[i["id"]]
            q = i["prompt"][len("User: "):-len("\nAssistant: ")]
            if q in g["output"] or g["output"].lstrip().startswith("User:"):
                echoes += 1
            runaways += 1 if g.get("hit_cap") else 0
            eos_n += 1 if g.get("eos") else 0
        return {
            "items": len(pool),
            "generalisation": (sum(1 for i in ans if correct(i)) / len(ans)) if ans else None,
            "per_family": {f: (c / t if t else None) for f, (c, t) in sorted(fam.items())},
            "family_counts": {f: t for f, (c, t) in sorted(fam.items())},
            "arithmetic": (sum(1 for i in arith if correct(i)) / len(arith)) if arith else None,
            "abstention_recall": (sum(1 for i in abst if refused(i)) / len(abst)) if abst else None,
            "over_abstention": (sum(1 for i in ans if refused(i)) / len(ans)) if ans else None,
            "eos_rate": eos_n / len(pool) if pool else None,
            "echoes": echoes,
            "runaways_at_cap": runaways,
        }

    base = metrics(set())
    report = {"base": base}
    if defect_ids:
        unknown = defect_ids - {i["id"] for i in items}
        if unknown:
            sys.exit(f"defects reference unknown items: {sorted(unknown)[:3]}")
        report["excluding_defects"] = metrics(defect_ids)
        report["defects"] = defects
    return report

def verdict(m, probe=False):
    if probe:
        ok = m["generalisation"] is not None and m["generalisation"] >= 0.95
        return {"memorisation_pass": ok,
                "rule": "exact-answer >= 95% on trained-instance probe"}
    checks = {
        "generalisation >= 80%": m["generalisation"] >= 0.80,
        "every family >= 50%": all(v >= 0.50 for v in m["per_family"].values()),
        "arithmetic families >= 60%": m["arithmetic"] >= 0.60,
        "abstention >= 85%": m["abstention_recall"] >= 0.85,
        "over-abstention <= 5%": m["over_abstention"] <= 0.05,
        "coherence: EOS >= 95%": m["eos_rate"] >= 0.95,
        "coherence: zero echoes": m["echoes"] == 0,
    }
    return {"checks": checks, "form_pass": all(checks.values()),
            "note": "certification requires form_pass on forms A, B and C"}

def pct(x):
    return "n/a" if x is None else f"{100 * x:.1f}%"

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--form"); ap.add_argument("--manifest")
    ap.add_argument("--probe"); ap.add_argument("--seal")
    ap.add_argument("--generations", required=True)
    ap.add_argument("--defects")
    ap.add_argument("--out")
    a = ap.parse_args()

    if a.probe:
        items = load_jsonl(Path(a.probe))
        if a.seal and sha256_file(Path(a.probe)) != a.seal:
            sys.exit("SEAL MISMATCH — probe file does not match its recorded seal")
        probe = True
    else:
        if not (a.form and a.manifest):
            sys.exit("certification mode needs --form and --manifest")
        manifest = json.loads(Path(a.manifest).read_text())
        form_path = Path(a.form)
        entry = next((v for v in manifest["forms"].values()
                      if v["file"] == form_path.name), None)
        if entry is None:
            sys.exit(f"{form_path.name} not in manifest")
        actual = sha256_file(form_path)
        if actual != entry["sha256"]:
            sys.exit(f"SEAL MISMATCH — {form_path.name}: manifest "
                     f"{entry['sha256'][:16]}… != file {actual[:16]}…")
        items = load_jsonl(form_path)
        probe = False

    gens = load_jsonl(Path(a.generations))
    defects = load_jsonl(Path(a.defects)) if a.defects else []
    rep = score(items, gens, defects)
    rep["verdict_base"] = verdict(rep["base"], probe)
    if "excluding_defects" in rep:
        rep["verdict_excluding_defects"] = verdict(rep["excluding_defects"], probe)

    m = rep["base"]
    print(f"items scored: {m['items']}  (probe mode: {probe})")
    if probe:
        print(f"memorisation exact-answer: {pct(m['generalisation'])}")
    else:
        print(f"generalisation: {pct(m['generalisation'])}   "
              f"arithmetic: {pct(m['arithmetic'])}")
        for f, v in m["per_family"].items():
            print(f"  family {f:<18} {pct(v)}  (n={m['family_counts'][f]})")
        print(f"abstention recall: {pct(m['abstention_recall'])}   "
              f"over-abstention: {pct(m['over_abstention'])}")
        print(f"coherence: EOS {pct(m['eos_rate'])}, echoes {m['echoes']}, "
              f"runaways at cap {m['runaways_at_cap']}")
    print("verdict:", json.dumps(rep["verdict_base"]))
    if a.out:
        Path(a.out).write_text(json.dumps(rep, indent=2) + "\n")

if __name__ == "__main__":
    main()
