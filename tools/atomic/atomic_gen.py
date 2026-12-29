#!/usr/bin/env python3
"""tools/atomic/atomic_gen.py — Atomic Competence programme generator.

Teaches REUSABLE OPERATIONS, not answer tables (Andrei, 2026-12-29 21:54):
place value, comparison, carrying (addition), borrowing (subtraction),
digit multiplication, chaining. Every item's trace is a digit-level
procedure emitted by a builder; an INDEPENDENT verifier (closed-form
recompute from params + a full audit of every equation stated in the
trace + written-digit assembly check) must pass before an item is
emitted. No builder output is trusted.

House TSV row format (same as tools/v2_gate.cor / tools/ace):
  kind \t atomic \t structure \t prompt \t completion \t expected \t params

Subcommands:
  pool OP LEVEL N SEED OUT      training pool for one operation/level
  genset OP LEVEL N SEED OUT --exclude POOLFILE
                                unseen-operand micro-gate set (operand-
                                disjoint from the pool by params key)
  verify FILE                   re-verify every item in a TSV file
"""
import argparse, random, re, sys

VER = "atomic-1.0.0"
PLACES = ["ones", "tens", "hundreds", "thousands", "ten-thousands"]

TRAIN_NAMES = ["Mina", "Oren", "Talia", "Bram", "Sana", "Ivo", "Lena",
               "Marco", "Priya", "Tomas", "Nia", "Felix", "Anya", "Ravi",
               "Elif", "Jonas"]
GEN_NAMES = ["Cleo", "Dario", "Mira", "Sten", "Aiko", "Rune", "Vera",
             "Emil", "Hana", "Piotr", "Ines", "Kofi", "Lotte", "Silas"]
OBJECTS = ["marbles", "stickers", "pages", "bottles", "seats", "coins",
           "cards", "steps"]


def digits(n):
    return [int(c) for c in str(n)][::-1]  # ones first


def dig(n, i):
    d = digits(n)
    return d[i] if i < len(d) else 0


def ndig(n):
    return len(str(n))


# ---------------------------------------------------------------------------
# Trace builders. Each returns (think_text, answer). The think text states
# only values it has just derived, in one rigid narration per operation.
# ---------------------------------------------------------------------------

def carry_trace(a, b):
    parts = []
    carry = 0
    top = max(ndig(a), ndig(b))
    i = 0
    while i < top or carry:
        da, db = dig(a, i), dig(b, i)
        s0 = da + db
        s = s0 + carry
        w, c = s % 10, s // 10
        if carry:
            parts.append("%s: %d + %d = %d; add the carry: %d + %d = %d; "
                         "write %d, carry %d."
                         % (PLACES[i], da, db, s0, s0, carry, s, w, c))
        else:
            parts.append("%s: %d + %d = %d; write %d, carry %d."
                         % (PLACES[i], da, db, s, w, c))
        carry = c
        i += 1
    r = a + b
    parts.append("Sum: %d." % r)
    return " ".join(parts), str(r)


def borrow_trace(a, b):
    d = digits(a) + [0] * (max(ndig(a), ndig(b)) - ndig(a))
    parts = []
    top = max(ndig(a - b), 1)  # narrate only columns the result occupies
    for i in range(top):
        db = dig(b, i)
        if d[i] >= db:
            parts.append("%s: %d - %d = %d; write %d."
                         % (PLACES[i], d[i], db, d[i] - db, d[i] - db))
        else:
            # walk up to the first nonzero digit, narrating the chain
            j = i + 1
            while d[j] == 0:
                j += 1
            chain = []
            chain.append("%s: %d - %d cannot. Borrow from the %s: %d becomes %d."
                         % (PLACES[i], d[i], db, PLACES[j], d[j], d[j] - 1))
            d[j] -= 1
            for k in range(j - 1, i, -1):
                chain.append("The %s becomes 10, lends 1, and keeps 9."
                             % PLACES[k])
                d[k] = 9
            d[i] += 10
            chain.append("The %s becomes %d. %s: %d - %d = %d; write %d."
                         % (PLACES[i], d[i], PLACES[i], d[i], db,
                            d[i] - db, d[i] - db))
            parts.extend(chain)
    r = a - b
    parts.append("Difference: %d." % r)
    return " ".join(parts), str(r)


def muld_trace(a, d):
    """a x d (d single digit) by place parts."""
    parts = ["%d * %d by parts." % (a, d)]
    total = 0
    terms = []
    for i, da in enumerate(digits(a)):
        if da == 0:
            continue
        p = da * (10 ** i)
        if i == 0:
            parts.append("%s part: %d * %d = %d." % (PLACES[i], da, d, da * d))
        else:
            parts.append("%s part: %d * %d = %d, so %d * %d = %d."
                         % (PLACES[i], da, d, da * d, p, d, p * d))
        total += p * d
        terms.append(p * d)
    if len(terms) > 1:
        run = terms[0]
        steps = []
        for t in terms[1:]:
            steps.append("%d + %d = %d" % (run, t, run + t))
            run += t
        parts.append("Add the parts: %s." % "; ".join(steps))
    parts.append("Product: %d." % total)
    return " ".join(parts), str(total)


def mul2_trace(a, b):
    """a x b (both 2-digit) by partial products over b's places."""
    d1, d2 = b % 10, b // 10
    t1, _ = muld_trace(a, d1)
    parts = ["First, %s" % t1]
    hi = a * (d2 * 10)
    parts.append("Then %d * %d: %d * %d = %d, so %d * %d = %d."
                 % (a, d2 * 10, a, d2, a * d2, a, d2 * 10, hi))
    parts.append("Add the parts: %d + %d = %d." % (a * d1, hi, a * b))
    parts.append("Product: %d." % (a * b))
    return " ".join(parts), str(a * b)


def cmp_trace(a, b):
    if a == b:
        return ("Compare place by place: every digit of %d matches %d, "
                "so they are the same." % (a, b)), "same"
    big, small = max(a, b), min(a, b)
    if ndig(a) != ndig(b):
        t = ("%d has %d digits and %d has %d digits. More digits means "
             "larger, so %d is larger." % (a, ndig(a), b, ndig(b), big))
        return t, str(big)
    notes = []
    for i in range(ndig(a) - 1, -1, -1):
        da, db = dig(a, i), dig(b, i)
        if da == db:
            notes.append("The %s digits are equal (%d)." % (PLACES[i], da))
        else:
            notes.append("The %s digits differ: %d and %d. %d is larger, "
                         "so %d is larger."
                         % (PLACES[i], da, db, max(da, db), big))
            break
    return " ".join(notes), str(big)


def div_trace(n, d):
    """Long division assembled from cmp + muld + borrow atoms."""
    q_digits = []
    rem = 0
    parts = []
    started = False
    cur = 0
    for i in range(ndig(n) - 1, -1, -1):
        cur = rem * 10 + dig(n, i)
        if not started and cur < d:
            parts.append("Take %d: %d < %d, so take another digit."
                         % (cur, cur, d))
            rem = cur
            continue
        started = True
        qd = cur // d
        prod = qd * d
        newrem = cur - prod
        parts.append("%d into %d goes %d: %d * %d = %d, %d - %d = %d."
                     % (d, cur, qd, qd, d, prod, cur, prod, newrem))
        q_digits.append(qd)
        rem = newrem
    q = int("".join(str(x) for x in q_digits)) if q_digits else 0
    parts.append("Quotient %d, remainder %d." % (q, rem))
    return " ".join(parts), q, rem


# ---------------------------------------------------------------------------
# Item generators. Each returns dict(kind, structure, question, completion,
# expected, params). traced=True wraps the trace; traced=False is direct.
# ---------------------------------------------------------------------------

def wrap(think, ans):
    return "<|think|>%s<|answer|>%s" % (think, ans)


def gen_pv(rng, level, traced):
    if level == 1:
        n = rng.randint(10, 99)
    elif level == 2:
        n = rng.randint(100, 999)
    else:
        n = rng.randint(1000, 99999)
    sub = rng.choice(["digit_value", "digit_at", "parts_missing", "assemble"]
                     + (["count_place"] if level == 3 else []))
    i = rng.randrange(ndig(n))
    dv = dig(n, i)
    if sub == "digit_value":
        val = dv * (10 ** i)
        q = "In the number %d, what is the value of the digit %d?" % (n, dv)
        # ensure the digit asked about is unambiguous: pick a place, ask by place
        q = ("In the number %d, what is the value of the %s digit?"
             % (n, PLACES[i]))
        think = ("The %s digit of %d is %d, and its value is %d."
                 % (PLACES[i], n, dv, val))
        return it("pv", level, sub, q, wrap(think, str(val)) if traced else str(val),
                  str(val), "pv:%d,%d" % (n, i))
    if sub == "digit_at":
        q = "In the number %d, which digit is in the %s place?" % (n, PLACES[i])
        think = "Reading %d by places, the %s digit is %d." % (n, PLACES[i], dv)
        return it("pv", level, sub, q, wrap(think, str(dv)) if traced else str(dv),
                  str(dv), "pv:%d,%d" % (n, i))
    if sub == "parts_missing":
        val = dv * (10 ** i)
        parts = [dig(n, k) * (10 ** k) for k in range(ndig(n) - 1, -1, -1)]
        shown = ["___" if k == i else str(parts[ndig(n) - 1 - k])
                 for k in range(ndig(n) - 1, -1, -1)]
        # rebuild in display order (highest place first)
        disp = []
        for k in range(ndig(n) - 1, -1, -1):
            disp.append("___" if k == i else str(dig(n, k) * (10 ** k)))
        q = "%d = %s. What number belongs in the blank?" % (n, " + ".join(disp))
        think = ("The blank is the %s part of %d, which is %d."
                 % (PLACES[i], n, val))
        return it("pv", level, sub, q, wrap(think, str(val)) if traced else str(val),
                  str(val), "pv:%d,%d" % (n, i))
    if sub == "count_place":
        place = rng.choice([1, 2])
        val = n // (10 ** place)
        q = "How many %s are in %d?" % (PLACES[place], n)
        if n % (10 ** place) == 0:
            think = "%d is exactly %d %s." % (n, val, PLACES[place])
        else:
            think = ("%d is %d %s with %d left over."
                     % (n, val, PLACES[place], n % (10 ** place)))
        return it("pv", level, sub, q, wrap(think, str(val)) if traced else str(val),
                  str(val), "pv:%d,%d" % (n, place))
    # assemble
    parts = [dig(n, k) * (10 ** k) for k in range(ndig(n) - 1, -1, -1)
             if dig(n, k) != 0]
    q = "What number is %s?" % " + ".join(str(p) for p in parts)
    steps = []
    run = parts[0]
    for p in parts[1:]:
        steps.append("%d + %d = %d" % (run, p, run + p))
        run += p
    think = ("Add the parts: %s. The number is %d."
             % ("; ".join(steps) + "." if steps else "single part", n))
    return it("pv", level, sub, q, wrap(think, str(n)) if traced else str(n),
              str(n), "pv:%d,asm" % n)


def gen_cmp(rng, level, traced):
    if level == 1:
        a = rng.randint(10, 99)
        b = rng.randint(10, 99)
        while dig(a, 1) == dig(b, 1) or a == b:
            b = rng.randint(10, 99)
    elif level == 2:
        a = rng.randint(100, 999)
        b = rng.randint(100, 999)
        while a == b:
            b = rng.randint(100, 999)
        if rng.random() < 0.15:
            b = a  # equality subtype
    else:
        a = rng.randint(1000, 99999)
        b = rng.randint(1000, 99999)
        while a == b:
            b = rng.randint(1000, 99999)
    sub = "pair"
    if level == 3 and rng.random() < 0.35:
        sub = "triple"
        c = rng.randint(1000, 99999)
        while c in (a, b):
            c = rng.randint(1000, 99999)
        vals = [a, b, c]
        big = max(vals)
        q = "Which is the largest of %d, %d and %d?" % (a, b, c)
        # narration: highest place where they differ
        top = ndig(big) - 1
        notes = []
        for i in range(top, -1, -1):
            ds = [dig(v, i) for v in vals]
            if len(set(ds)) == 1:
                notes.append("The %s digits are all %d." % (PLACES[i], ds[0]))
            else:
                notes.append("The %s digits are %s. The largest is %d, "
                             "so %d is the largest."
                             % (PLACES[i], ", ".join(str(x) for x in ds),
                                max(ds), big))
                break
        think = " ".join(notes)
        return it("cmp", level, sub, q, wrap(think, str(big)) if traced else str(big),
                  str(big), "cmp:%d,%d,%d" % (a, b, c))
    if a == b:
        think, ans = cmp_trace(a, b)
        q = "Are %d and %d the same number, or different?" % (a, b)
        return it("cmp", level, "equal", q,
                  wrap(think, ans) if traced else ans, ans, "cmp:%d,%d" % (a, b))
    ask_smaller = rng.random() < 0.4
    think, big = cmp_trace(a, b)
    if ask_smaller:
        small = str(min(a, b))
        think = think.replace("so %d is larger." % max(a, b),
                              "so %d is larger and %d is smaller."
                              % (max(a, b), min(a, b)))
        q = "Which is smaller, %d or %d?" % (a, b)
        return it("cmp", level, sub, q, wrap(think, small) if traced else small,
                  small, "cmp:%d,%d" % (a, b))
    q = "Which is larger, %d or %d?" % (a, b)
    return it("cmp", level, sub, q, wrap(think, big) if traced else big,
              big, "cmp:%d,%d" % (a, b))


def _skin(rng, names, verb_a, verb_b, unit):
    nm = rng.choice(names)
    obj = rng.choice(OBJECTS)
    return nm, obj


def gen_carry(rng, level, traced, names):
    if level == 1:
        while True:
            a, b = rng.randint(11, 99), rng.randint(11, 99)
            carries = sum(1 for i in range(2)
                          if dig(a, i) + dig(b, i) + (1 if i and dig(a, 0) + dig(b, 0) >= 10 else 0) >= 10)
            if carries <= 1:
                break
    elif level == 2:
        if rng.random() < 0.5:
            a, b = rng.randint(11, 99), rng.randint(11, 99)
        else:
            a, b = rng.randint(100, 999), rng.randint(11, 99)
    else:
        a, b = rng.randint(100, 9999), rng.randint(100, 999)
        if rng.random() < 0.3:  # carry cascade
            a = rng.randint(1, 9) * 100 + 99 if rng.random() < 0.5 else a
            b = rng.randint(1, 99)
    think, ans = carry_trace(a, b)
    if level >= 2 and rng.random() < 0.35:
        nm, obj = _skin(rng, names, None, None, None)
        q = ("%s has %d %s. %s buys %d more %s. How many %s does %s have now?"
             % (nm, a, obj, nm, b, obj, obj, nm))
    else:
        q = "Compute %d + %d." % (a, b)
    return it("carry", level, "col", q, wrap(think, ans) if traced else ans,
              ans, "carry:%d,%d" % (a, b))


def gen_borrow(rng, level, traced, names):
    if level == 1:
        while True:
            a = rng.randint(21, 99)
            b = rng.randint(11, a - 1)
            if dig(a, 0) < dig(b, 0) and dig(a, 1) > dig(b, 1):
                break
    elif level == 2:
        if rng.random() < 0.5:
            a, b = rng.randint(21, 99), rng.randint(11, 98)
        else:
            a, b = rng.randint(100, 999), rng.randint(11, 99)
        if b >= a:
            a, b = b + rng.randint(1, 50), a
    else:
        if rng.random() < 0.45:  # borrow across zero
            a = rng.randint(2, 9) * 100 + rng.randint(0, 9)
            b = rng.randint(101, a - 1)
            while dig(a, 1) != 0:
                a = rng.randint(2, 9) * 100 + rng.randint(0, 9)
                b = rng.randint(101, a - 1)
        else:
            a, b = rng.randint(1000, 9999), rng.randint(100, 999)
            if b >= a:
                a, b = b + rng.randint(1, 200), a
    think, ans = borrow_trace(a, b)
    if level >= 2 and rng.random() < 0.35:
        nm, obj = _skin(rng, names, None, None, None)
        q = ("%s had %d %s. %s gives %d %s away. How many %s are left?"
             % (nm, a, obj, nm, b, obj, obj))
    else:
        q = "Compute %d - %d." % (a, b)
    return it("borrow", level, "col", q, wrap(think, ans) if traced else ans,
              ans, "borrow:%d,%d" % (a, b))


def gen_muld(rng, level, traced, names):
    if level == 1:
        if rng.random() < 0.10:  # the atom table itself (81 facts, not thousands)
            a, d = rng.randint(2, 9), rng.randint(2, 9)
            q = "Compute %d * %d." % (a, d)
            think = "%d * %d = %d." % (a, d, a * d)
            return it("muld", level, "table", q,
                      wrap(think, str(a * d)) if traced else str(a * d),
                      str(a * d), "muld:%d,%d" % (a, d))
        a, d = rng.randint(11, 99), rng.randint(2, 9)
        think, ans = muld_trace(a, d)
        q = "Compute %d * %d." % (a, d)
        return it("muld", level, "dist", q, wrap(think, ans) if traced else ans,
                  ans, "muld:%d,%d" % (a, d))
    if level == 2:
        a, d = rng.randint(101, 999), rng.randint(2, 9)
        think, ans = muld_trace(a, d)
        if rng.random() < 0.35:
            nm, obj = _skin(rng, names, None, None, None)
            q = ("There are %d boxes with %d %s in each box. "
                 "How many %s are there in total?" % (d, a, obj, obj))
        else:
            q = "Compute %d * %d." % (a, d)
        return it("muld", level, "dist", q, wrap(think, ans) if traced else ans,
                  ans, "muld:%d,%d" % (a, d))
    a, b = rng.randint(11, 99), rng.randint(11, 99)
    think, ans = mul2_trace(a, b)
    q = "Compute %d * %d." % (a, b)
    return it("muld", level, "partial", q, wrap(think, ans) if traced else ans,
              ans, "muld:%d,%d" % (a, b))


def gen_chain(rng, level, traced, names):
    if level == 1:
        mode = rng.choice(["add_mul", "mul_sub", "sub_mul", "mul_add"])
        if mode in ("add_mul", "sub_mul"):
            a, b = rng.randint(21, 99), rng.randint(21, 99)
            if mode == "sub_mul" and b >= a:
                a, b = b + rng.randint(1, 40), a
            d = rng.randint(2, 9)
            if mode == "add_mul":
                t1, r1 = carry_trace(a, b)
                mid = a + b
                verb = "Add %d and %d, then multiply the result by %d." % (a, b, d)
            else:
                t1, r1 = borrow_trace(a, b)
                mid = a - b
                verb = ("Subtract %d from %d, then multiply the result by %d."
                        % (b, a, d))
            t2, ans = muld_trace(mid, d)
            think = "%s Then multiply. %s" % (t1, t2)
            return it("chain", level, mode, verb,
                      wrap(think, ans) if traced else ans, ans,
                      "chain:%d,%d,%d" % (a, b, d))
        a, d = rng.randint(21, 99), rng.randint(2, 9)
        c = rng.randint(11, 99)
        t1, r1 = muld_trace(a, d)
        mid = a * d
        if mode == "mul_sub":
            if c >= mid:
                c = rng.randint(11, mid - 1)
            t2, ans = borrow_trace(mid, c)
            verb = ("Multiply %d by %d, then subtract %d from the result."
                    % (a, d, c))
        else:
            t2, ans = carry_trace(mid, c)
            verb = ("Multiply %d by %d, then add %d to the result."
                    % (a, d, c))
        think = "%s Then continue. %s" % (t1, t2)
        return it("chain", level, mode, verb,
                  wrap(think, ans) if traced else ans, ans,
                  "chain:%d,%d,%d" % (a, d, c))
    # level 2: long division assembled from the atoms.
    # Draws are bounded by construction so n is always 3 digits
    # (an unbounded re-roll here hung: for d >= 92 no quotient works).
    d = rng.randint(12, 90)
    quo = rng.randint(11, 999 // d)
    rem = rng.randint(0, min(d - 1, 999 - d * quo))
    n = d * quo + rem
    think, q, r = div_trace(n, d)
    if rng.random() < 0.5:
        qq = ("Divide %d by %d. What is the remainder?" % (n, d))
        return it("chain", level, "div_rem", qq,
                  wrap(think, str(r)) if traced else str(r), str(r),
                  "div:%d,%d" % (n, d))
    qq = ("How many full groups of %d are in %d?" % (d, n))
    return it("chain", level, "div_quo", qq,
              wrap(think, str(q)) if traced else str(q), str(q),
              "div:%d,%d" % (n, d))


GENS = {"pv": lambda rng, lvl, tr, nm: gen_pv(rng, lvl, tr),
        "cmp": lambda rng, lvl, tr, nm: gen_cmp(rng, lvl, tr),
        "carry": gen_carry, "borrow": gen_borrow, "muld": gen_muld,
        "chain": gen_chain}


def it(kind, level, sub, question, completion, expected, params):
    return dict(kind=kind, structure="%s_l%d_%s" % (kind, level, sub),
                question=question, completion=completion,
                expected=expected, params=params)


# ---------------------------------------------------------------------------
# Independent verifier. Recomputes every answer closed-form from params,
# audits EVERY equation stated anywhere in the completion, and checks the
# written-digit assembly for column procedures. Shares no code with the
# trace builders above (only the trivial digit helpers).
# ---------------------------------------------------------------------------

EQ = re.compile(r"(\d+) (\+|-|\*) (\d+) = (\d+)")


def closed_form(kind, params):
    body = params.split(";")[0]
    op, rest = body.split(":", 1)
    v = rest.split(",")
    if op == "pv":
        n = int(v[0])
        if v[1] == "asm":
            return str(n)
        i = int(v[1])
        return None  # pv value depends on subtype; handled in verify_item
    if op == "cmp":
        vals = [int(x) for x in v]
        return None
    if op == "carry":
        return str(int(v[0]) + int(v[1]))
    if op == "borrow":
        return str(int(v[0]) - int(v[1]))
    if op == "muld":
        return str(int(v[0]) * int(v[1]))
    if op == "chain":
        a, b, c = int(v[0]), int(v[1]), int(v[2])
        return None  # mode-dependent; handled in verify_item
    if op == "div":
        return None
    return None


def verify_item(item):
    """Returns (ok, why). Independent of the builders."""
    kind = item["kind"]
    body = item["params"].split(";")[0]
    op, rest = body.split(":", 1)
    v = rest.split(",")
    exp = item["expected"]
    comp = item["completion"]
    struct = item["structure"]
    # 1. closed-form expected check
    if op == "carry":
        if exp != str(int(v[0]) + int(v[1])):
            return False, "carry closed-form"
    elif op == "borrow":
        if int(v[0]) < int(v[1]):
            return False, "borrow negative"
        if exp != str(int(v[0]) - int(v[1])):
            return False, "borrow closed-form"
    elif op == "muld":
        if exp != str(int(v[0]) * int(v[1])):
            return False, "muld closed-form"
    elif op == "pv":
        n = int(v[0])
        if v[1] == "asm":
            if exp != str(n):
                return False, "pv asm"
            # the question's parts must sum to n
            q = item["question"]
            m = re.search(r"What number is ([\d +]+)\?", q)
            if not m or sum(int(x) for x in m.group(1).split(" + ")) != n:
                return False, "pv asm parts"
        else:
            i = int(v[1])
            d = digits(n)
            dv = d[i] if i < len(d) else 0
            if "digit_value" in struct or "parts_missing" in struct:
                if exp != str(dv * (10 ** i)):
                    return False, "pv value"
            elif "digit_at" in struct:
                if exp != str(dv):
                    return False, "pv digit"
            elif "count_place" in struct:
                if exp != str(n // (10 ** i)):
                    return False, "pv count"
    elif op == "cmp":
        vals = [int(x) for x in v]
        if "equal" in struct:
            if vals[0] != vals[1] or exp != "same":
                return False, "cmp equal"
        elif len(vals) == 3:
            if exp != str(max(vals)):
                return False, "cmp triple"
        else:
            want = min(vals) if "smaller" in item["question"] else max(vals)
            if exp != str(want):
                return False, "cmp pair"
    elif op == "chain":
        a, b, c = int(v[0]), int(v[1]), int(v[2])
        if "add_mul" in struct:
            want = (a + b) * c
        elif "sub_mul" in struct:
            want = (a - b) * c
        elif "mul_sub" in struct:
            want = a * b - c
        elif "mul_add" in struct:
            want = a * b + c
        else:
            return False, "chain mode"
        if exp != str(want):
            return False, "chain closed-form"
    elif op == "div":
        n, d = int(v[0]), int(v[1])
        if "div_rem" in struct:
            if exp != str(n % d):
                return False, "div rem"
        else:
            if exp != str(n // d):
                return False, "div quo"
    # 2. audit every equation stated in the completion
    for m in EQ.finditer(comp):
        x, o, y, z = int(m.group(1)), m.group(2), int(m.group(3)), int(m.group(4))
        got = x + y if o == "+" else (x - y if o == "-" else x * y)
        if got != z:
            return False, "trace equation %s" % m.group(0)
    # 3. written-digit assembly for column procedures
    if op in ("carry", "borrow") and "<|think|>" in comp:
        writes = re.findall(r"write (\d+)", comp)
        if writes:
            assembled = "".join(writes)[::-1]
            # borrow/carry write one digit per column, ones first
            if assembled != exp:
                return False, "written digits %s != %s" % (assembled, exp)
    # 4. completion must end with the expected answer
    if "<|answer|>" in comp:
        tail = comp.rsplit("<|answer|>", 1)[1]
        if tail != exp:
            return False, "answer tail"
    else:
        if comp != exp:
            return False, "direct completion"
    # 5. length guard (pack envelope is 256 tokens; stay well under)
    if len(item["question"]) + len(comp) > 700:
        return False, "too long"
    return True, ""


# ---------------------------------------------------------------------------
# Emission (house TSV format)
# ---------------------------------------------------------------------------

def esc(s):
    return s.replace("\\", "\\\\").replace("\n", "\\n").replace("\t", "\\t")


def row(item):
    return "\t".join([esc(item["kind"]), esc("atomic"), esc(item["structure"]),
                      esc("User: " + item["question"] + "\nAssistant: "),
                      esc(item["completion"]), esc(item["expected"]),
                      esc(item["params"] + ";src=atomic_gen;ver=" + VER)]) + "\n"


def key_of(item):
    return (item["kind"], item["params"].split(";")[0])


def load_keys(path):
    keys = set()
    with open(path, encoding="utf-8") as f:
        for line in f:
            line = line.rstrip("\n")
            if not line:
                continue
            flds = line.split("\t")
            prm = flds[6]
            # unescape minimally for the key (params contain no escapes)
            keys.add((flds[0], prm.split(";")[0]))
    return keys


def build(op, level, n, seed, names, exclude_keys):
    rng = random.Random(seed)
    out, seen = [], set(exclude_keys)
    guard = 0
    while len(out) < n:
        guard += 1
        if guard > n * 60:
            raise SystemExit("generation starved for %s L%d" % (op, level))
        traced = (len(out) % 2 == 0)
        item = GENS[op](rng, level, traced, names)
        k = key_of(item)
        if k in seen:
            continue
        ok, why = verify_item(item)
        if not ok:
            raise SystemExit("VERIFIER REJECT %s %s: %s" % (op, item["structure"], why))
        seen.add(k)
        out.append(item)
    return out


def emit(items, out_path):
    with open(out_path, "w", encoding="utf-8") as f:
        for item in items:
            f.write(row(item))
    print("wrote %d items -> %s" % (len(items), out_path))


# Operand-space caps: a pool can never hold more unique operands than the
# space contains (pv L1 = 90 two-digit numbers keyed by operand). Pool
# sizes are capped to the space, never padded by repeating operands.
POOL_CAPS = {("pv", 1): 180, ("pv", 2): 800, ("muld", 1): 620}


def main():
    ap = argparse.ArgumentParser()
    sub = ap.add_subparsers(dest="cmd", required=True)
    for name in ("pool", "genset"):
        p = sub.add_parser(name)
        p.add_argument("op")
        p.add_argument("level", type=int)
        p.add_argument("n", type=int)
        p.add_argument("seed", type=int)
        p.add_argument("out")
        p.add_argument("--exclude", default=None)
        p.add_argument("--gen-names", action="store_true")
    p = sub.add_parser("verify")
    p.add_argument("file")
    args = ap.parse_args()
    if args.cmd in ("pool", "genset"):
        exclude = load_keys(args.exclude) if args.exclude else set()
        cap = POOL_CAPS.get((args.op, args.level))
        n = min(args.n, cap) if cap is not None else args.n
        names = GEN_NAMES if args.gen_names else TRAIN_NAMES
        items = build(args.op, args.level, n, args.seed, names, exclude)
        emit(items, args.out)
    elif args.cmd == "verify":
        bad = 0
        n = 0
        with open(args.file, encoding="utf-8") as f:
            for line in f:
                line = line.rstrip("\n")
                if not line:
                    continue
                flds = line.split("\t")
                assert len(flds) == 7, "row shape"
                def un(s):
                    return s.replace("\\n", "\n").replace("\\t", "\t").replace("\\\\", "\\")
                prompt = un(flds[3])
                item = dict(kind=un(flds[0]), structure=un(flds[2]),
                            question=prompt[6:-len("\nAssistant: ")],
                            completion=un(flds[4]), expected=un(flds[5]),
                            params=un(flds[6]))
                ok, why = verify_item(item)
                n += 1
                if not ok:
                    bad += 1
                    if bad <= 10:
                        print("VERIFY FAIL %s %s: %s" % (item["kind"], item["structure"], why))
        print("verified %d items, %d failures" % (n, bad))
        sys.exit(1 if bad else 0)


if __name__ == "__main__":
    main()
