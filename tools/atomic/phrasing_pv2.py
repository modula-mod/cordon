#!/usr/bin/env python3
"""tools/atomic/phrasing_pv2.py — SECOND held-out phrasing probe for PV L1.

Sealed under the completeness directive (2026-12-29 23:24). Once the
Phrasing Forge trains breadth, probe 1 (phrasing_pv.py) becomes a
trained-breadth regression check; this probe's six families were
invented after the Forge and appear in NO training material, so the
unfamiliar-phrasing axis keeps its meaning:

  ph2_first_digit  "What is the value of the first digit of 83?"  -> 80
  ph2_trade        "Trade 47 ones for tens: how many tens?"      -> 4
  ph2_ten_more     "What number is ten more than 47?"            -> 57
  ph2_round        "Round 47 to the nearest ten."                -> 50
  ph2_spell        "Spell the number 47 in words."               -> forty-seven
  ph2_left_over    "83 = 8 groups of ten + __ ones. The blank?"  -> 3

60 items (10 per family), answers by construction. Bar: >= 90%.

Usage: phrasing_pv2.py OUT [SEED]
"""
import hashlib, random, sys

ONES = ["zero", "one", "two", "three", "four", "five", "six", "seven",
        "eight", "nine", "ten", "eleven", "twelve", "thirteen", "fourteen",
        "fifteen", "sixteen", "seventeen", "eighteen", "nineteen"]
TENS = ["", "", "twenty", "thirty", "forty", "fifty", "sixty", "seventy",
        "eighty", "ninety"]


def words(n):
    if n < 20:
        return ONES[n]
    t, o = divmod(n, 10)
    return TENS[t] + ("-" + ONES[o] if o else "")


def esc(s):
    return s.replace("\\", "\\\\").replace("\n", "\\n").replace("\t", "\\t")


def row(struct, q, completion, expected, params):
    prompt = "User: %s\nAssistant: " % q
    return "\t".join(["pv", "phrasing2", esc(struct), esc(prompt),
                      esc(completion), esc(expected), esc(params)])


def gen(seed):
    rng = random.Random(seed)
    items = []
    used = set()

    def draw():
        while True:
            n = rng.randint(10, 99)
            if n not in used:
                used.add(n)
                return n

    for _ in range(10):  # first/last digit value
        n = draw(); t, o = divmod(n, 10)
        if rng.random() < 0.5:
            q = "What is the value of the first digit of %d?" % n
            exp = str(t * 10)
        else:
            q = "What is the value of the last digit of %d?" % n
            exp = str(o)
        items.append(row("ph2_first_digit", q, "<|answer|>%s" % exp, exp,
                         "ph2:%d;src=phrasing_pv2;ver=1" % n))
    for _ in range(10):  # trade ones for tens
        n = draw(); t, o = divmod(n, 10)
        q = ("If you trade %d ones for groups of ten, how many tens do "
             "you get?" % n)
        items.append(row("ph2_trade", q, "<|answer|>%d" % t, str(t),
                         "ph2:%d;src=phrasing_pv2;ver=1" % n))
    for _ in range(10):  # ten more / ten less
        n = draw()
        if rng.random() < 0.5:
            q = "What number is ten more than %d?" % n
            exp = str(n + 10)
        else:
            q = "What number is ten less than %d?" % n
            exp = str(n - 10)
        items.append(row("ph2_ten_more", q, "<|answer|>%s" % exp, exp,
                         "ph2:%d;src=phrasing_pv2;ver=1" % n))
    for _ in range(10):  # round to nearest ten
        n = draw(); t, o = divmod(n, 10)
        exp = str(t * 10 + (10 if o >= 5 else 0))
        q = "Round %d to the nearest ten." % n
        items.append(row("ph2_round", q, "<|answer|>%s" % exp, exp,
                         "ph2:%d;src=phrasing_pv2;ver=1" % n))
    for _ in range(10):  # spell in words
        n = draw()
        exp = words(n)
        q = "Spell the number %d in words." % n
        items.append(row("ph2_spell", q, "<|answer|>%s" % exp, exp,
                         "ph2:%d;src=phrasing_pv2;ver=1" % n))
    for _ in range(10):  # groups-of-ten equation blank
        n = draw(); t, o = divmod(n, 10)
        q = "%d = %d groups of ten + __ ones. What belongs in the blank?" % (n, t)
        items.append(row("ph2_left_over", q, "<|answer|>%d" % o, str(o),
                         "ph2:%d;src=phrasing_pv2;ver=1" % n))
    rng.shuffle(items)
    return items


def main():
    out = sys.argv[1]
    seed = int(sys.argv[2]) if len(sys.argv) > 2 else 20270101
    items = gen(seed)
    with open(out, "w", encoding="utf-8") as f:
        f.write("\n".join(items) + "\n")
    with open(out, "rb") as f:
        h = hashlib.sha256(f.read()).hexdigest()
    print("wrote %d items -> %s sha256=%s" % (len(items), out, h))


if __name__ == "__main__":
    main()
