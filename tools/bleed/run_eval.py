#!/usr/bin/env python3
"""Cordon Bleed prototype evaluation.

Runs the checker over eval_cases.json (the V2 gate's verbatim failure
samples + genuinely provable claims), compares per-claim marks against
gold labels, and reports — FALSE-PROVEN FIRST, because a claim marked
PROVEN that should not be is the dangerous error this mechanism exists
to prevent.

Also runs the checker-outage case: with Pandora pointed at a dead port,
a definitional claim must come back TESTING with state UNAVAILABLE —
never PROVEN by default.

Writes eval_results.json beside this file and prints a summary.
Exit code 0 iff there are zero false-PROVEN marks (marking accuracy is
reported, not gated — the prototype's honesty requirement is that the
dangerous error is zero and everything else is measured).
"""

import json
import os
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bleed  # noqa: E402

HERE = os.path.dirname(os.path.abspath(__file__))


def main():
    with open(os.path.join(HERE, "eval_cases.json")) as f:
        spec = json.load(f)
    record = spec["record"]
    pandora = bleed.Pandora()

    rows = []
    false_proven, missed_proven, other_errors = [], [], []
    per_class = {}
    total = correct = 0

    for case in spec["cases"]:
        payload = {k: (record if v == "$RECORD" else v)
                   for k, v in case["case"].items()}
        if case["mode"] == "precheck":
            result = bleed.check_claims_precheck(payload, pandora)
        else:
            result = bleed.check_answer(payload, pandora)
        got = result["claims"]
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

    summary = {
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
        "rows": rows,
    }
    with open(os.path.join(HERE, "eval_results.json"), "w") as f:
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
    return 0 if not false_proven and outage_ok else 1


if __name__ == "__main__":
    sys.exit(main())
