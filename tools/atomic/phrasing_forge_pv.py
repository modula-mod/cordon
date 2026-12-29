#!/usr/bin/env python3
"""tools/atomic/phrasing_forge_pv.py — the Phrasing Forge for place value L1.

Andrei's completeness directive (2026-12-29 23:24): mastery is the FULL
MATRIX — unseen operands AND unfamiliar phrasing AND retention (plus
code at its gate level). The phrasing result (pv-l1-a1: 6/60 on held-out
phrasings) showed a template-bound skill. The Forge's output goes INTO
TRAINING: the same operation rendered across many surface forms, so the
skill is trained as an operation, not as a set of templates.

12 families x 80 = 960 items, 2-digit operands, answers by construction,
~half short house-style traces, half direct. The held-out probes
(phrasing_pv.py, phrasing_pv2.py) are never trained on; their exact
templates do not appear here. After Forge training, probe 1 becomes a
trained-breadth regression check and probe 2 remains the genuinely
unfamiliar-phrasing axis.

Usage: phrasing_forge_pv.py OUT [SEED]
"""
import hashlib, random, sys

ONES = ["zero", "one", "two", "three", "four", "five", "six", "seven",
        "eight", "nine", "ten", "eleven", "twelve", "thirteen", "fourteen",
        "fifteen", "sixteen", "seventeen", "eighteen", "nineteen"]
TENS = ["", "", "twenty", "thirty", "forty", "fifty", "sixty", "seventy",
        "eighty", "ninety"]
NAMES = ["Mia", "Leo", "Ana", "Tom", "Zoe", "Eli", "Nia", "Sam", "Ivy",
         "Max", "Lena", "Omar", "Ruth", "Carl", "Dana", "Paul", "Sara",
         "Ben", "Kira", "Adam", "Nora", "Hugo", "Elif", "Marco", "Sana"]
THINGS = ["apples", "marbles", "stickers", "books", "coins", "cards",
          "shells", "buttons", "pencils", "stones", "beads", "stamps"]


def words(n):
    if n < 20:
        return ONES[n]
    t, o = divmod(n, 10)
    return TENS[t] + ("-" + ONES[o] if o else "")


def esc(s):
    return s.replace("\\", "\\\\").replace("\n", "\\n").replace("\t", "\\t")


def row(struct, q, completion, expected, params):
    prompt = "User: %s\nAssistant: " % q
    return "\t".join(["pv", "forge", esc(struct), esc(prompt),
                      esc(completion), esc(expected), esc(params)])


def gen(seed):
    rng = random.Random(seed)
    items = []

    def D():
        return rng.randint(10, 99)

    def comp(exp, think=None):
        if think and rng.random() < 0.5:
            return think
        return "<|answer|>%s" % exp

    for _ in range(80):  # assemble, several syntaxes
        n = D(); t, o = divmod(n, 10)
        form = rng.randrange(3)
        if form == 0:
            q = "What number do you get from %d + %d?" % (t * 10, o)
        elif form == 1:
            q = "Add the parts: %d and %d. What number is it?" % (t * 10, o)
        else:
            q = "%d plus %d equals which number?" % (t * 10, o)
        exp = str(n)
        items.append(row("fg_assemble", q,
                         comp(exp, "<|think|>%d + %d = %d.<|answer|>%s"
                              % (t * 10, o, n, exp)), exp,
                         "fg:%d;src=forge;ver=1" % n))
    for _ in range(80):  # digit_at
        n = D(); t, o = divmod(n, 10)
        place = rng.random() < 0.5
        d, pname = (t, "tens") if place else (o, "ones")
        form = rng.randrange(3)
        if form == 0:
            q = "Which digit sits in the %s place of %d?" % (pname, n)
        elif form == 1:
            q = "Look at %d. Tell me the %s digit." % (n, pname)
        else:
            q = "The %s digit of %d is which digit?" % (pname, n)
        exp = str(d)
        items.append(row("fg_digit_at", q, comp(exp), exp,
                         "fg:%d;src=forge;ver=1" % n))
    for _ in range(80):  # digit_value
        n = D(); t, o = divmod(n, 10)
        place = rng.random() < 0.5
        val, pname = (t * 10, "tens") if place else (o, "ones")
        form = rng.randrange(3)
        if form == 0:
            q = "What is the %s digit worth in %d?" % (pname, n)
        elif form == 1:
            q = "In %d, the %s digit stands for what value?" % (n, pname)
        else:
            q = "Give the value of the %s place in %d." % (pname, n)
        exp = str(val)
        items.append(row("fg_digit_value", q,
                         comp(exp, "<|think|>The %s digit of %d is worth %s."
                              "<|answer|>%s" % (pname, n, exp, exp)), exp,
                         "fg:%d;src=forge;ver=1" % n))
    for _ in range(80):  # parts_missing
        n = D(); t, o = divmod(n, 10)
        miss_tens = rng.random() < 0.5
        if miss_tens:
            q = rng.choice(["%d = __ + %d. Fill in the blank." % (n, o),
                            "Complete: %d = __ + %d." % (n, o)])
            exp = str(t * 10)
        else:
            q = rng.choice(["%d = %d + __. Fill in the blank." % (n, t * 10),
                            "Complete: %d = %d + __." % (n, t * 10)])
            exp = str(o)
        items.append(row("fg_parts_missing", q, comp(exp), exp,
                         "fg:%d;src=forge;ver=1" % n))
    for _ in range(80):  # worth_alt
        n = D(); t, o = divmod(n, 10)
        d, val = (t, t * 10) if rng.random() < 0.5 else (o, o)
        q = rng.choice(["The digit %d in %d represents how much?" % (d, n),
                        "How much does the %d represent in %d?" % (d, n)])
        exp = str(val)
        items.append(row("fg_worth", q, comp(exp), exp,
                         "fg:%d;src=forge;ver=1" % n))
    for _ in range(80):  # groups / count the tens or ones
        n = D(); t, o = divmod(n, 10)
        tens = rng.random() < 0.5
        if tens:
            q = rng.choice(["Count the tens inside %d." % n,
                            "%d contains how many tens?" % n,
                            "How many full tens can you pull out of %d?" % n])
            exp = str(t)
        else:
            q = rng.choice(["Count the single ones inside %d." % n,
                            "%d contains how many ones?" % n])
            exp = str(o)
        items.append(row("fg_count", q, comp(exp), exp,
                         "fg:%d;src=forge;ver=1" % n))
    for _ in range(80):  # split
        n = D(); t, o = divmod(n, 10)
        exp = "%d and %d" % (t * 10, o)
        q = rng.choice(["Break %d into its two parts: __ and __." % n,
                        "What two parts make %d? Answer: __ and __." % n])
        items.append(row("fg_split", q,
                         comp(exp, "<|think|>%d = %d + %d.<|answer|>%s"
                              % (n, t * 10, o, exp)), exp,
                         "fg:%d;src=forge;ver=1" % n))
    for _ in range(80):  # compose from tens/ones counts
        n = D(); t, o = divmod(n, 10)
        q = rng.choice(["Build the number with %d tens and %d ones." % (t, o),
                        "%d tens and %d ones make what number?" % (t, o),
                        "A number is built from %d tens and %d ones. "
                        "Name the number." % (t, o)])
        exp = str(n)
        items.append(row("fg_compose", q,
                         comp(exp, "<|think|>%d tens is %d, plus %d ones "
                              "is %d.<|answer|>%s" % (t, t * 10, o, n, exp)),
                         exp, "fg:%d;src=forge;ver=1" % n))
    for _ in range(80):  # expand
        n = D(); t, o = divmod(n, 10)
        exp = "%d + %d" % (t * 10, o)
        q = rng.choice(["Show %d as a sum of its parts." % n,
                        "%d expanded is ___ + ___. Fill in the sum." % n,
                        "Write out %d as tens plus ones, as a sum." % n])
        items.append(row("fg_expand", q, comp(exp), exp,
                         "fg:%d;src=forge;ver=1" % n))
    for _ in range(80):  # number words -> digits, varied surfaces
        n = D()
        form = rng.randrange(3)
        if form == 0:
            q = "How do you write %s as a number?" % words(n)
        elif form == 1:
            q = "%s in numerals is ___." % (words(n)[0].upper() + words(n)[1:])
        else:
            q = "%s has %s %s. Write the count with digits." % (
                rng.choice(NAMES), words(n), rng.choice(THINGS))
        exp = str(n)
        items.append(row("fg_words", q, comp(exp), exp,
                         "fg:%d;src=forge;ver=1" % n))
    for _ in range(80):  # word problems: tens/ones in context
        n = D(); t, o = divmod(n, 10)
        name, thing = rng.choice(NAMES), rng.choice(THINGS)
        tens = rng.random() < 0.5
        if tens:
            q = ("%s packs %s into boxes of ten. With %d %s, how many full "
                 "boxes does %s fill?" % (name, thing, n, thing, name))
            exp = str(t)
        else:
            q = ("%s packs %s into boxes of ten. With %d %s, how many %s "
                 "are left over?" % (name, thing, n, thing, thing))
            exp = str(o)
        items.append(row("fg_boxes", q,
                         comp(exp, "<|think|>%d is %d tens and %d ones."
                              "<|answer|>%s" % (n, t, o, exp)), exp,
                         "fg:%d;src=forge;ver=1" % n))
    for _ in range(80):  # place-name answer (word answer)
        n = D(); t, o = divmod(n, 10)
        d, pname = (t, "tens") if rng.random() < 0.5 else (o, "ones")
        q = rng.choice(["In %d, the digit %d is in which place?" % (n, d),
                        "Name the place of the digit %d in %d." % (d, n)])
        items.append(row("fg_place_name", q, comp(pname), pname,
                         "fg:%d;src=forge;ver=1" % n))
    rng.shuffle(items)
    return items


def main():
    out = sys.argv[1]
    seed = int(sys.argv[2]) if len(sys.argv) > 2 else 20261231
    items = gen(seed)
    with open(out, "w", encoding="utf-8") as f:
        f.write("\n".join(items) + "\n")
    with open(out, "rb") as f:
        h = hashlib.sha256(f.read()).hexdigest()
    print("wrote %d items -> %s sha256=%s" % (len(items), out, h))


if __name__ == "__main__":
    main()
