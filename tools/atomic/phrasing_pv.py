#!/usr/bin/env python3
"""tools/atomic/phrasing_pv.py — unfamiliar-phrasing probe for place value L1.

Built under Andrei's ruling (2026-12-29 23:00): the pv-l1 candidate does
not advance until place value survives REWORDING — new phrasings of the
same operation, not just new operands. Five phrasing families, none of
which appear in the training pool's templates:

  phr_worth    "In the number 83, how much is the 8 worth?"      -> 80
  phr_howmany  "How many tens are there in 47?"                  -> 4
  phr_expand   "Write 47 in expanded form."                      -> 40 + 7
  phr_compose  "A number has 5 tens and 3 ones. What is it?"     -> 53
  phr_words    "Write forty-seven in digits."                    -> 47

60 items (12 per family), 2-digit operands, answers computed by
construction. Bar stated in advance: >= 90% (54/60) = survives
rewording; 80-89% = partial, advancement not clean; < 80% = fails.

Usage: phrasing_pv.py OUT [SEED]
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
    return "\t".join(["pv", "phrasing", esc(struct), esc(prompt),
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

    for _ in range(12):  # worth
        n = draw()
        t, o = divmod(n, 10)
        if rng.random() < 0.5:
            q = "In the number %d, how much is the %d worth?" % (n, t)
            exp = str(t * 10)
        else:
            q = "In the number %d, how much is the %d worth?" % (n, o)
            exp = str(o)
        items.append(row("phr_worth", q, "<|answer|>%s" % exp, exp,
                         "phr:%d;src=phrasing_pv;ver=1" % n))
    for _ in range(12):  # how many
        n = draw()
        t, o = divmod(n, 10)
        if rng.random() < 0.5:
            q = "How many tens are there in %d?" % n
            exp = str(t)
        else:
            q = "How many ones are there in %d?" % n
            exp = str(o)
        items.append(row("phr_howmany", q, "<|answer|>%s" % exp, exp,
                         "phr:%d;src=phrasing_pv;ver=1" % n))
    for _ in range(12):  # expand
        n = draw()
        t, o = divmod(n, 10)
        exp = "%d + %d" % (t * 10, o)
        items.append(row("phr_expand", "Write %d in expanded form." % n,
                         "<|answer|>%s" % exp, exp,
                         "phr:%d;src=phrasing_pv;ver=1" % n))
    for _ in range(12):  # compose
        n = draw()
        t, o = divmod(n, 10)
        q = "A number has %d tens and %d ones. What is the number?" % (t, o)
        items.append(row("phr_compose", q, "<|answer|>%d" % n, str(n),
                         "phr:%d;src=phrasing_pv;ver=1" % n))
    for _ in range(12):  # words
        n = draw()
        q = "Write %s in digits." % words(n)
        items.append(row("phr_words", q, "<|answer|>%d" % n, str(n),
                         "phr:%d;src=phrasing_pv;ver=1" % n))
    rng.shuffle(items)
    return items


def main():
    out = sys.argv[1]
    seed = int(sys.argv[2]) if len(sys.argv) > 2 else 20261229
    items = gen(seed)
    with open(out, "w", encoding="utf-8") as f:
        f.write("\n".join(items) + "\n")
    with open(out, "rb") as f:
        h = hashlib.sha256(f.read()).hexdigest()
    print("wrote %d items -> %s sha256=%s" % (len(items), out, h))


if __name__ == "__main__":
    main()
