#!/usr/bin/env python3
"""tools/ace/ace_profile.py — ACE weakness profiler + mix planner.

Consumes a probe score TSV written by ace_model.cor `probe`
(rows: kind, level, structure, ok, abstained, eos, raw — tab-separated)
and produces:
  * a weakness profile (JSON): per family, per difficulty level accuracy,
    and the family's ABILITY EDGE — the highest level at which accuracy is
    still >= 0.80 (all lower levels also >= 0.80); the level above the edge
    is where the family breaks;
  * a mix plan (JSON) for ace_gen.py: per-family weight (weakness-driven,
    with a retention floor so strong families are not starved out of the
    mix) and per-level shares concentrated at the edge: 50% at the edge,
    30% one level above (stretch), 20% spread below (retention). A family
    that fails level 1 (edge 0) is trained at levels 1-2 only; a family at
    edge 5 trains mostly at 5.

Usage: ace_profile.py SCORES.tsv --out profile.json --plan plan.json
"""
import argparse, json, sys
from collections import defaultdict

EDGE_BAR = 0.80

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("scores")
    ap.add_argument("--out", required=True)
    ap.add_argument("--plan", required=True)
    args = ap.parse_args()

    cell = defaultdict(lambda: [0, 0])   # (fam, level) -> [hits, n]
    fams = {}
    with open(args.scores, encoding="utf-8") as f:
        for line in f:
            parts = line.rstrip("\n").split("\t")
            if len(parts) < 4:
                continue
            fam, level, ok = parts[0], int(parts[1]), int(parts[3])
            cell[(fam, level)][0] += ok
            cell[(fam, level)][1] += 1
            fams.setdefault(fam, [0, 0])
            fams[fam][0] += ok
            fams[fam][1] += 1

    profile = {"edge_bar": EDGE_BAR, "families": {}}
    plan = {"families": {}}
    print("%-10s %6s | per-level accuracy (edge marked *)" % ("family", "acc"))
    for fam in sorted(fams):
        hits, n = fams[fam]
        acc = hits / n if n else 0.0
        levels = {}
        edge = 0
        for lv in range(1, 6):
            h, m = cell.get((fam, lv), [0, 0])
            la = (h / m) if m else None
            levels[str(lv)] = {"n": m, "hits": h, "acc": la}
            if la is not None and la >= EDGE_BAR and lv == edge + 1:
                edge = lv
        # weakness: mean shortfall across measured levels
        meas = [v["acc"] for v in levels.values() if v["acc"] is not None]
        weakness = 1.0 - (sum(meas) / len(meas)) if meas else 1.0
        weight = 0.15 + weakness
        if edge == 0:
            shares = {"1": 0.7, "2": 0.3}
        elif edge >= 5:
            shares = {"4": 0.25, "5": 0.75}
        elif edge == 1:
            shares = {"1": 0.7, "2": 0.3}
        else:
            shares = {str(edge): 0.5, str(edge + 1): 0.3}
            low = [str(l) for l in range(1, edge)]
            for l in low:
                shares[l] = 0.2 / len(low)
        profile["families"][fam] = {"n": n, "hits": hits, "acc": acc,
                                    "edge": edge, "weakness": weakness,
                                    "levels": levels}
        plan["families"][fam] = {"weight": weight, "edge": edge,
                                 "level_shares": shares}
        row = " ".join(("%5.2f%s" % (levels[str(l)]["acc"], "*" if l == edge else " "))
                       if levels[str(l)]["acc"] is not None else "    - "
                       for l in range(1, 6))
        print("%-10s %6.3f | %s" % (fam, acc, row))
    with open(args.out, "w", encoding="utf-8") as f:
        json.dump(profile, f, indent=1, sort_keys=True)
    with open(args.plan, "w", encoding="utf-8") as f:
        json.dump(plan, f, indent=1, sort_keys=True)
    print("profile -> %s ; plan -> %s" % (args.out, args.plan))
    return 0

if __name__ == "__main__":
    sys.exit(main())
