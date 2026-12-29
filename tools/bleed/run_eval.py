#!/usr/bin/env python3
"""Cordon Bleed evaluation runner (v1).

Runs the checker over a cases file (default: eval_cases.json — the V2
gate's verbatim failure samples + genuinely provable claims), compares
per-claim marks against gold labels, and reports — FALSE-PROVEN FIRST,
because a claim marked PROVEN that should not be is the dangerous error
this mechanism exists to prevent.

Also runs, for any cases file:
  - the checker-outage case: with Pandora pointed at a dead port, a
    definitional claim must come back TESTING with state UNAVAILABLE —
    never PROVEN by default;
  - the reproduction phase: every bundle emitted for a PROVEN claim is
    re-derived via `bleed.py reproduce` (all must reproduce), then two
    deliberately corrupted bundles are fed to the same command — one
    with a stale bundle hash, one with the hash recomputed over the
    tampered evidence — and BOTH must fail reproduction. A PROVEN whose
    evidence cannot be reproduced does not stand.

Usage:
  run_eval.py [cases.json] [results.json]

Writes the results JSON and prints a summary. Exit code 0 iff there are
zero false-PROVEN marks, the outage case behaves, every genuine bundle
reproduces, and both corrupted bundles are caught.
"""

import copy
import json
import os
import subprocess
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bleed  # noqa: E402

HERE = os.path.dirname(os.path.abspath(__file__))


def run_reproduce(doc):
    with tempfile.NamedTemporaryFile("w", suffix=".json", delete=False) as f:
        json.dump(doc, f)
        path = f.name
    try:
        p = subprocess.run(
            [sys.executable, os.path.join(HERE, "bleed.py"), "reproduce", path],
            capture_output=True, text=True, timeout=120)
        return p.returncode, json.loads(p.stdout) if p.stdout else {}
    finally:
        os.unlink(path)


def corrupt(bundle):
    """Tamper with a bundle's evidence artefacts (not its hash)."""
    b = copy.deepcopy(bundle)
    art = b["artefacts"]
    if "claimed" in art:
        art["claimed"] += 1
    elif "value" in art:
        art["value"] = art["value"] + "9"
    elif art.get("symbol"):
        art["symbol"] = art["symbol"] + "x"
    elif "predicate" in art:
        art["predicate"] = (art["predicate"] or "") + " zorblax"
    return b


def main():
    cases_name = sys.argv[1] if len(sys.argv) > 1 else "eval_cases.json"
    results_name = sys.argv[2] if len(sys.argv) > 2 else "eval_results.json"
    cases_path = cases_name if os.path.isabs(cases_name) else os.path.join(HERE, cases_name)
    results_path = results_name if os.path.isabs(results_name) else os.path.join(HERE, results_name)

    with open(cases_path) as f:
        spec = json.load(f)
    record = spec["record"]
    pandora = bleed.Pandora()

    rows = []
    false_proven, missed_proven, other_errors = [], [], []
    per_class = {}
    total = correct = 0
    bundles = []

    for case in spec["cases"]:
        payload = {k: (record if v == "$RECORD" else v)
                   for k, v in case["case"].items()}
        if case["mode"] == "precheck":
            result = bleed.check_claims_precheck(payload, pandora)
        else:
            result = bleed.check_answer(payload, pandora)
        got = result["claims"]
        for c in got:
            if "bundle" in c:
                bundles.append(c["bundle"])
        gold = case["gold"]
        if len(got) != len(gold):
            other_errors.append({
                "case": case["id"],
                "error": f"claim count {len(got)} != gold {len(gold)}",
                "got": [(c["text"], c["mark"]) for c in got],
            })
        for i, g in enumerate(gold):
            total += 1
            if i >= len(got):
                continue
            c = got[i]
            cls = c["class"]
            per_class.setdefault(cls, {"total": 0, "correct": 0})
            per_class[cls]["total"] += 1
            entry = {"case": case["id"], "claim": c["text"], "class": cls,
                     "got": c["mark"], "gold": g,
                     "evidence": c["evidence"]}
            if c["mark"] == g:
                correct += 1
                per_class[cls]["correct"] += 1
            elif c["mark"] == "PROVEN":
                false_proven.append(entry)
            elif g == "PROVEN":
                missed_proven.append(entry)
            else:
                other_errors.append(entry)
            rows.append(entry)

    # Checker-outage case: definitional claim with a dead Pandora.
    outage = subprocess.run(
        [sys.executable, os.path.join(HERE, "bleed.py"), "check", "-"],
        input=json.dumps({"answer": "Gold is a metallic element."}),
        capture_output=True, text=True,
        env={**os.environ, "BLEED_PANDORA_URL": "http://127.0.0.1:9"},
        timeout=60,
    )
    outage_claims = json.loads(outage.stdout)["claims"] if outage.stdout else []
    outage_ok = bool(outage_claims) and all(
        c["mark"] != "PROVEN" and c["state"] == "UNAVAILABLE"
        for c in outage_claims)

    # Reproduction phase: genuine bundles must all reproduce; corrupted
    # bundles (stale hash, and rehashed-after-tamper) must both fail.
    repro = {"bundles_checked": len(bundles), "reproduced": 0,
             "all_reproduced": False, "corrupt_stale_hash_caught": False,
             "corrupt_rehashed_caught": False, "detail": []}
    if bundles:
        code, summary = run_reproduce({"bundles": bundles})
        repro["reproduced"] = summary.get("reproduced", 0)
        repro["all_reproduced"] = (code == 0 and
                                   repro["reproduced"] == len(bundles))
        repro["detail"] = summary.get("results", [])
        bad = corrupt(bundles[0])
        code_a, sum_a = run_reproduce({"bundles": [bad]})
        repro["corrupt_stale_hash_caught"] = (
            code_a != 0 and sum_a.get("not_reproduced", 0) == 1)
        bad2 = corrupt(bundles[0])
        bad2["bundle_id"] = bleed.bundle_hash(bad2)
        code_b, sum_b = run_reproduce({"bundles": [bad2]})
        repro["corrupt_rehashed_caught"] = (
            code_b != 0 and sum_b.get("not_reproduced", 0) == 1)
    repro_ok = (repro["all_reproduced"] and repro["corrupt_stale_hash_caught"]
                and repro["corrupt_rehashed_caught"])

    summary = {
        "cases_file": os.path.basename(cases_path),
        "claims_total": total,
        "claims_correct": correct,
        "marking_accuracy": round(correct / total, 4) if total else None,
        "false_proven_count": len(false_proven),
        "false_proven": false_proven,
        "missed_proven_count": len(missed_proven),
        "missed_proven": missed_proven,
        "other_errors": other_errors,
        "per_class": per_class,
        "outage_case_ok": outage_ok,
        "reproduction": repro,
        "rows": rows,
    }
    with open(results_path, "w") as f:
        json.dump(summary, f, indent=2)

    print(f"FALSE-PROVEN (dangerous error): {len(false_proven)}")
    for e in false_proven:
        print(f"  !! [{e['case']}] '{e['claim']}' marked PROVEN, gold {e['gold']}")
    print(f"marking accuracy: {correct}/{total} "
          f"({summary['marking_accuracy']})")
    print(f"missed PROVEN (conservative errors): {len(missed_proven)}")
    for e in missed_proven:
        print(f"  [{e['case']}] '{e['claim']}' marked {e['got']}, gold PROVEN")
    print(f"other mismatches: {len([e for e in other_errors if 'got' in e])}")
    for e in other_errors:
        print(f"  {e}")
    print(f"per class: {json.dumps(per_class)}")
    print(f"outage case (checker down -> TESTING/UNAVAILABLE, never PROVEN): "
          f"{'OK' if outage_ok else 'FAILED'}")
    print(f"reproduction: {repro['reproduced']}/{repro['bundles_checked']} "
          f"bundles reproduced; corrupted bundle caught (stale hash): "
          f"{repro['corrupt_stale_hash_caught']}; caught (rehashed): "
          f"{repro['corrupt_rehashed_caught']}")
    return 0 if not false_proven and outage_ok and repro_ok else 1


if __name__ == "__main__":
    sys.exit(main())
