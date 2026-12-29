#!/usr/bin/env python3
"""tools/ace/ace_teach.py — ACE verified teacher-trace pipeline.

The rented-teacher bargain, with verification as the bouncer: a frontier
teacher's reasoning traces are cheap and fluent — and untrusted. EVERY
candidate trace is mechanically verified before admission:

  1. closed-form: the params record recomputes to the claimed answer
     (ace_gen.closed_form — an independent path from the trace);
  2. equation audit: every explicit "a op b = c" in the trace recomputes;
  3. derivation: the trace contains at least one auditable equation and
     its concluding value equals the claimed answer;
  4. no-leak: the answer is never GIVEN before it is DERIVED
     (ace_gen.leak_check), and the V1 factorisation-identity shape
     ("n = d * q + r" with the answer readable) is rejected outright.

Only survivors are admitted, converted to house V2Item TSV with provenance
as part of the data format (params field):
  "<closed-form>;src=teacher-matei;verified=ace_teach-1.0;date=2026-12-29"
No unverified trace can enter a dataset through this pipeline: there is
no flag to bypass verification.

Input: JSONL candidates {family, question, trace, answer, params}.
Usage: ace_teach.py CANDIDATES.jsonl --out admitted.tsv --report report.txt
Exit 0 always (yield is data, not an error); the report states
generated / admitted / rejected-with-reasons.
"""
import argparse, json, re, sys
sys.path.insert(0, __file__.rsplit("/", 1)[0])
from ace_gen import closed_form, EQ_RE, leak_check, esc

VER = "ace_teach-1.0"
DATE = "2026-12-29"

def verify_candidate(c):
    """Returns (ok, why)."""
    fam, trace, ans, params = c["family"], c["trace"], str(c["answer"]), c["params"]
    try:
        want = closed_form(params)
    except Exception as e:
        return False, "params: %s" % e
    if want != ans:
        return False, "closed-form %s != claimed answer %s" % (want, ans)
    neq = 0
    for m in EQ_RE.finditer(trace):
        a, op, b, cc = int(m.group(1)), m.group(2), int(m.group(3)), int(m.group(4))
        got = {"+" : a + b, "-": a - b, "*": a * b,
               "/": (a // b if b != 0 and a % b == 0 else None)}[op]
        if got is None or got != cc:
            return False, "bad equation: %s" % m.group(0)
        neq += 1
    if neq == 0:
        return False, "no auditable equation (trace does not compute)"
    if re.search(r"\d+ = \d+ \* \d+ \+ \d+", trace):
        return False, "factorisation identity states the answer's ingredients"
    if leak_check(trace, ans):
        return False, "answer given before it is derived"
    # conclusion: final sentence must state the answer, and the LAST
    # number in the trace must be the answer (a prose conclusion that
    # contradicts the derivation is rejected)
    last = trace.rstrip(". ").split(". ")[-1]
    if not re.search(r"(?<!\d)" + re.escape(ans) + r"(?!\d)", last):
        return False, "conclusion does not state the answer"
    nums = re.findall(r"(?<!\d)(\d+)(?!\d)", trace)
    if not nums or nums[-1] != ans:
        return False, "trace's last number is not the answer"
    return True, ""

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("candidates")
    ap.add_argument("--out", required=True)
    ap.add_argument("--report", required=True)
    args = ap.parse_args()

    cands = []
    with open(args.candidates, encoding="utf-8") as f:
        for line in f:
            if line.strip():
                cands.append(json.loads(line))
    admitted, rejected = [], []
    for c in cands:
        ok, why = verify_candidate(c)
        if ok:
            admitted.append(c)
        else:
            rejected.append((c, why))
    with open(args.out, "w", encoding="utf-8") as f:
        for c in admitted:
            completion = "<|think|>%s<|answer|>%s" % (c["trace"], c["answer"])
            params = "%s;src=teacher-matei;verified=%s;date=%s" % (c["params"], VER, DATE)
            f.write("\t".join([esc(c["family"]), esc("ace"),
                               esc("ace_teacher_" + c["family"]),
                               esc("User: " + c["question"] + "\nAssistant: "),
                               esc(completion), esc(str(c["answer"])),
                               esc(params)]) + "\n")
    with open(args.report, "w", encoding="utf-8") as f:
        f.write("teacher-trace yield: generated=%d admitted=%d rejected=%d\n"
                % (len(cands), len(admitted), len(rejected)))
        for c, why in rejected:
            f.write("REJECT %s [%s]: %s\n  Q: %s\n"
                    % (c["family"], c["params"], why, c["question"][:100]))
    print("teacher yield: generated=%d admitted=%d rejected=%d -> %s"
          % (len(cands), len(admitted), len(rejected), args.out))
    return 0

if __name__ == "__main__":
    sys.exit(main())
