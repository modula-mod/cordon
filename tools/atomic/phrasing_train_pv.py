#!/usr/bin/env python3
"""tools/atomic/phrasing_train_pv.py — phrasing-DIVERSITY supplement for pv L1.

Stress material for the weakness the unfamiliar-phrasing probe exposed
(pv-l1-a1: 6/60 on held-out phrasings). Six training families whose
surfaces are DISJOINT from the probe's five families
(tools/atomic/phrasing_pv.py) — the probe stays held out and is never
trained on. The supplement teaches the same operation through different
wordings, which is the ACE stress response: stress at the ability edge.

  ptr_worth_alt   "The 8 in 83 stands for how much?"            -> 80
  ptr_groups      "How many groups of ten are hiding in 47?"    -> 4
  ptr_split       "Split 47 into its parts: __ and __."         -> 40 and 7
  ptr_reverse     "40 + 7 makes which number?"                  -> 47
  ptr_word_sent   "Mia counts forty-seven apples. Write her
                   count as a numeral."                         -> 47
  ptr_bigger      "In 47, which digit is bigger: the 4 or 7?"   -> 7

240 items (40 per family), 2-digit operands, answers by construction,
~half with a short house-style think trace, half direct.

Usage: phrasing_train_pv.py OUT [SEED]
"""
import hashlib, random, sys

ONES = ["zero", "one", "two", "three", "four", "five", "six", "seven",
        "eight", "nine", "ten", "eleven", "twelve", "thirteen", "fourteen",
        "fifteen", "sixteen", "seventeen", "eighteen", "nineteen"]
TENS = ["", "", "twenty", "thirty", "forty", "fifty", "sixty", "seventy",
        "eighty", "ninety"]
NAMES = ["Mia", "Leo", "Ana", "Tom", "Zoe", "Eli", "Nia", "Sam", "Ivy",
         "Max", "Lena", "Omar", "Ruth", "Carl", "Dana", "Paul"]
THINGS = ["apples", "marbles", "stickers", "books", "coins", "cards",
          "shells", "buttons"]


def words(n):
    if n < 20:
        return ONES[n]
    t, o = divmod(n, 10)
    return TENS[t] + ("-" + ONES[o] if o else "")


def esc(s):
    return s.replace("\\", "\\\\").replace("\n", "\\n").replace("\t", "\\t")


def row(struct, q, completion, expected, params):
    prompt = "User: %s\nAssistant: " % q
    return "\t".join(["pv", "atomic-supp", esc(struct), esc(prompt),
                      esc(completion), esc(expected), esc(params)])


def gen(seed):
    rng = random.Random(seed)
    items = []

    def draw():
        return rng.randint(10, 99)

    for _ in range(40):  # worth_alt
        n = draw(); t, o = divmod(n, 10)
        if rng.random() < 0.5:
            q = "The %d in %d stands for how much?" % (t, n)
            exp = str(t * 10)
            think = ("<|think|>The %d is in the tens place, so it stands "
                     "for %s.<|answer|>%s" % (t, exp, exp))
        else:
            q = "The %d in %d stands for how much?" % (o, n)
            exp = str(o)
            think = ("<|think|>The %d is in the ones place, so it stands "
                     "for %s.<|answer|>%s" % (o, exp, exp))
        comp = think if rng.random() < 0.5 else "<|answer|>%s" % exp
        items.append(row("ptr_worth_alt", q, comp, exp,
                         "supp:%d;src=phrasing_train_pv;ver=1" % n))
    for _ in range(40):  # groups
        n = draw(); t, o = divmod(n, 10)
        q = "How many groups of ten are hiding in %d?" % n
        exp = str(t)
        comp = ("<|think|>%d is %d tens and %d ones, so there are %s groups "
                "of ten.<|answer|>%s" % (n, t, o, exp, exp)
                if rng.random() < 0.5 else "<|answer|>%s" % exp)
        items.append(row("ptr_groups", q, comp, exp,
                         "supp:%d;src=phrasing_train_pv;ver=1" % n))
    for _ in range(40):  # split
        n = draw(); t, o = divmod(n, 10)
        exp = "%d and %d" % (t * 10, o)
        q = "Split %d into its parts: __ and __." % n
        comp = ("<|think|>%d = %d + %d, so the parts are %s.<|answer|>%s"
                % (n, t * 10, o, exp, exp) if rng.random() < 0.5
                else "<|answer|>%s" % exp)
        items.append(row("ptr_split", q, comp, exp,
                         "supp:%d;src=phrasing_train_pv;ver=1" % n))
    for _ in range(40):  # reverse
        n = draw(); t, o = divmod(n, 10)
        q = "%d + %d makes which number?" % (t * 10, o)
        exp = str(n)
        comp = ("<|think|>%d + %d = %d.<|answer|>%s" % (t * 10, o, n, exp)
                if rng.random() < 0.5 else "<|answer|>%s" % exp)
        items.append(row("ptr_reverse", q, comp, exp,
                         "supp:%d;src=phrasing_train_pv;ver=1" % n))
    for _ in range(40):  # word sentence
        n = draw()
        q = "%s counts %s %s. Write the count as a numeral." % (
            rng.choice(NAMES), words(n), rng.choice(THINGS))
        exp = str(n)
        items.append(row("ptr_word_sent", q, "<|answer|>%s" % exp, exp,
                         "supp:%d;src=phrasing_train_pv;ver=1" % n))
    for _ in range(40):  # bigger digit
        n = draw(); t, o = divmod(n, 10)
        if t == o:
            o = (o + 3) % 10
            n = t * 10 + o
        q = "In %d, which digit is bigger: the %d or the %d?" % (n, t, o)
        exp = str(max(t, o))
        items.append(row("ptr_bigger", q, "<|answer|>%s" % exp, exp,
                         "supp:%d;src=phrasing_train_pv;ver=1" % n))
    rng.shuffle(items)
    return items


def main():
    out = sys.argv[1]
    seed = int(sys.argv[2]) if len(sys.argv) > 2 else 20261230
    items = gen(seed)
    with open(out, "w", encoding="utf-8") as f:
        f.write("\n".join(items) + "\n")
    with open(out, "rb") as f:
        h = hashlib.sha256(f.read()).hexdigest()
    print("wrote %d items -> %s sha256=%s" % (len(items), out, h))


if __name__ == "__main__":
    main()
