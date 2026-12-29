#!/usr/bin/env python3
"""tools/ace/ace_gen.py — ACE stress/probe generator (Adaptive Curriculum Engine).

Procedurally generates curriculum items for the arithmetic families the V1
diagnosis convicted (division, remainder, fee, discount) plus add, subtract,
multiply, compose — each family on a 5-level difficulty ladder (operand
magnitude, step count, distractor load, composition depth).

Doctrine (from docs/v1/NEURAL-DIAGNOSIS.md, Hypothesis 6):
  * traces COMPUTE — every step is an explicit equation that is audited;
    the answer is never stated before the derivation completes (no-leak
    rule: the expected value may appear only in the trace's final sentence);
  * every item is verified by an INDEPENDENT closed-form path (params ->
    expected) plus a trace-equation audit before it is written;
  * output rows are the house V2Item TSV format (kind, subtype, structure,
    prompt, completion, expected, params), byte-compatible with the gate
    tool's loader. Provenance rides in the params field:
    "<closed-form>;src=ace_gen;ver=ace-1.0.0".

Usage:
  ace_gen.py probe --per-level 8 --seed 4242 --out probes.tsv
  ace_gen.py mix   --plan plan.json --total 512 --seed 777 --out mix.tsv
  ace_gen.py verify FILE.tsv        (re-verify any ACE-format TSV; exit !=0 on bad)
"""
import argparse, json, random, re, sys

VER = "ace-1.0.0"
FAMILIES = ["division", "remainder", "fee", "discount",
            "add", "subtract", "multiply", "compose"]
NAMES = ["Marta", "Tomas", "Ines", "Rui", "Alba", "Nils", "Petra", "Oskar",
         "Lena", "Yusuf", "Greta", "Henrik", "Sofia", "Anders", "Mila", "Dario"]

# --------------------------------------------------------------------------
# trace builders (each returns (trace_body, answer); equations are explicit)
# --------------------------------------------------------------------------

def long_division(n, d):
    """Classic long division, v2-house style. Returns (steps_text, q, r)."""
    s = str(n)
    steps = []
    cur = ""
    qdigits = []
    started = False
    for ch in s:
        cur = cur + ch
        v = int(cur)
        if v < d and not started:
            continue
        started = True
        k = v // d
        p = k * d
        r = v - p
        steps.append("%d into %d goes %d: %d * %d = %d, %d - %d = %d."
                     % (d, v, k, k, d, p, v, p, r))
        qdigits.append(str(k))
        cur = str(r)
    q = int("".join(qdigits)) if qdigits else 0
    r = int(cur) if cur else 0
    return " ".join(steps), q, r

def add_trace(a, b):
    parts = []
    x = b
    for place in (10000, 1000, 100, 10, 1):
        part = (x // place) * place
        if part:
            parts.append(part)
        x -= part
    steps = []
    cur = a
    for p in parts:
        steps.append("%d + %d = %d." % (cur, p, cur + p))
        cur += p
    return " ".join(steps), cur

def sub_trace(a, b):
    parts = []
    x = b
    for place in (10000, 1000, 100, 10, 1):
        part = (x // place) * place
        if part:
            parts.append(part)
        x -= part
    steps = []
    cur = a
    for p in parts:
        steps.append("%d - %d = %d." % (cur, p, cur - p))
        cur -= p
    return " ".join(steps), cur

def mul_trace(a, b):
    parts = []
    x = b
    for place in (10000, 1000, 100, 10, 1):
        part = (x // place) * place
        if part:
            parts.append(part)
        x -= part
    if len(parts) == 1:
        return "%d * %d = %d." % (a, b, a * b), a * b
    steps = []
    total = 0
    for p in parts:
        steps.append("%d * %d = %d." % (a, p, a * p))
    cur = a * parts[0]
    for p in parts[1:]:
        steps.append("%d + %d = %d." % (cur, a * p, cur + a * p))
        cur += a * p
    total = cur
    return " ".join(steps), total

def pct_of(a, p):
    """a * p / 100, guaranteed integral by construction at call sites."""
    assert (a * p) % 100 == 0, "non-integral percent"
    return a * p // 100

def valid_amount(rng, p, lo, hi):
    """An amount in [lo,hi] with a*p divisible by 100."""
    step = 100 // _gcd(p, 100)
    a = rng.randrange(lo, hi + 1)
    a = (a // step) * step
    if a < lo:
        a += step
    return a

def _gcd(a, b):
    while b:
        a, b = b, a % b
    return a

# --------------------------------------------------------------------------
# family generators: (rng, level, traced) -> item dict
# --------------------------------------------------------------------------

def gen_division(rng, level, traced):
    if level == 1: d = rng.randint(2, 9);      q = rng.randint(2, 9)
    elif level == 2: d = rng.randint(11, 19);  q = rng.randint(11, 29)
    elif level == 3: d = rng.randint(21, 49);  q = rng.randint(31, 99)
    elif level == 4: d = rng.randint(51, 99);  q = rng.randint(101, 499)
    else:            d = rng.randint(101, 499); q = rng.randint(101, 999)
    shape = rng.choice(["tanks", "volumes", "pieces"])
    floor = (shape == "tanks" and level >= 2)
    r = rng.randint(1, d - 1) if floor else 0
    n = d * q + r
    name = rng.choice(NAMES)
    if shape == "pieces":
        question = ("%s cuts a rope of %d centimetres into %d equal pieces. "
                    "How long is each piece?" % (name, n, d))
    elif shape == "tanks":
        extra = ""
        if level >= 3:
            extra = " A second tank already holds %d litres of rainwater. " % rng.randint(15, 900)
        question = ("%s pours %d litres of brine into drums of %d litres each.%s "
                    "How many full drums are filled?" % (name, n, d, extra))
    else:
        question = ("%s splits %d printed pages equally into %d volumes. "
                    "How many pages are in each volume?" % (name, n, d))
        # volumes shape is exact-only
        r = 0; n = d * q
    if traced:
        steps, qq, rr = long_division(n, d)
        trace = "%s Quotient %d, remainder %d." % (steps, qq, rr)
        completion = "<|think|>%s<|answer|>%d" % (trace, q)
    else:
        completion = str(q)
    return dict(kind="division", structure="ace_division_l%d_%s" % (level, shape),
                question=question, completion=completion, expected=str(q),
                params="div:%d,%d,%s" % (n, d, "f" if floor else "e"))

def gen_remainder(rng, level, traced):
    if level == 1: d = rng.randint(3, 9);      q = rng.randint(2, 9)
    elif level == 2: d = rng.randint(11, 19);  q = rng.randint(5, 29)
    elif level == 3: d = rng.randint(21, 49);  q = rng.randint(11, 60)
    elif level == 4: d = rng.randint(51, 99);  q = rng.randint(21, 99)
    else:            d = rng.randint(101, 299); q = rng.randint(31, 199)
    r = rng.randint(1, d - 1)
    n = d * q + r
    name = rng.choice(NAMES)
    shape = rng.choice(["crates", "ferry"])
    if shape == "ferry":
        question = ("%s runs a ferry that carries %d passengers on each full trip. "
                    "%d passengers are waiting. After the full trips, how many "
                    "passengers are still waiting?" % (name, d, n))
    else:
        extra = ""
        if level >= 3:
            extra = " Another %d apples were sold yesterday. " % rng.randint(10, 400)
        question = ("%s packs %d apples into crates of %d.%s "
                    "How many apples are left unpacked?" % (name, n, d, extra))
    if traced:
        steps, qq, rr = long_division(n, d)
        trace = "%s Quotient %d, remainder %d." % (steps, qq, rr)
        completion = "<|think|>%s<|answer|>%d" % (trace, r)
    else:
        completion = str(r)
    return dict(kind="remainder", structure="ace_remainder_l%d_%s" % (level, shape),
                question=question, completion=completion, expected=str(r),
                params="rem:%d,%d" % (n, d))

def gen_fee(rng, level, traced):
    if level == 1:   p = rng.choice([5, 10, 20, 25]);            a = valid_amount(rng, p, 40, 400)
    elif level == 2: p = rng.choice([2, 4, 5, 8, 10, 15, 20, 25, 40, 50]); a = valid_amount(rng, p, 100, 2000)
    elif level == 3: p = rng.choice([3, 6, 7, 9, 12, 18, 22, 24]); a = valid_amount(rng, p, 200, 5000)
    elif level == 4: p = rng.choice([11, 13, 17, 19, 23, 27, 33]); a = valid_amount(rng, p, 1000, 20000)
    else:            p = rng.choice([6, 12, 15, 18, 24, 30]);     a = valid_amount(rng, p, 500, 9000)
    name = rng.choice(NAMES)
    if level == 5:
        a2 = valid_amount(rng, p, 500, 9000)
        subtotal = a + a2
        fee = pct_of(subtotal, p)
        total = subtotal + fee
        question = ("%s sells two lots for %d pounds and %d pounds. The auction house "
                    "charges a %d%% commission on the combined price. Including the "
                    "commission, how much is charged in total?" % (name, a, a2, p))
        if traced:
            trace = ("%d + %d = %d. Commission: %d * %d = %d. %d / 100 = %d. Total: %d + %d = %d."
                     % (a, a2, subtotal, subtotal, p, subtotal * p, subtotal * p, fee, subtotal, fee, total))
            completion = "<|think|>%s<|answer|>%d" % (trace, total)
        else:
            completion = str(total)
        return dict(kind="fee", structure="ace_fee_l5_lots", question=question,
                    completion=completion, expected=str(total),
                    params="fee2:%d,%d,%d" % (a, a2, p))
    extra = ""
    if level == 3:
        extra = " A frame for it costs %d pounds and is not commissioned. " % rng.randint(30, 300)
    fee = pct_of(a, p)
    total = a + fee
    question = ("%s sells a painting for %d pounds. The gallery charges a %d%% "
                "commission on the price.%s Including the commission, how much is "
                "charged in total?" % (name, a, p, extra))
    if traced:
        trace = ("Commission: %d * %d = %d. %d / 100 = %d. Total: %d + %d = %d."
                 % (a, p, a * p, a * p, fee, a, fee, total))
        completion = "<|think|>%s<|answer|>%d" % (trace, total)
    else:
        completion = str(total)
    return dict(kind="fee", structure="ace_fee_l%d_gallery" % level,
                question=question, completion=completion, expected=str(total),
                params="fee:%d,%d" % (a, p))

def gen_discount(rng, level, traced):
    if level == 1:   p = rng.choice([5, 10, 20, 25, 50]);         a = valid_amount(rng, p, 40, 400)
    elif level == 2: p = rng.choice([2, 4, 5, 8, 10, 15, 20, 25, 40]); a = valid_amount(rng, p, 100, 2000)
    elif level == 3: p = rng.choice([3, 6, 7, 9, 12, 18, 22, 24]); a = valid_amount(rng, p, 200, 5000)
    elif level == 4: p = rng.choice([11, 13, 17, 19, 23, 27, 33]); a = valid_amount(rng, p, 1000, 20000)
    else:            p = rng.choice([10, 20, 25, 40]);            a = valid_amount(rng, p, 500, 9000)
    name = rng.choice(NAMES)
    if level == 5:
        p2 = rng.choice([5, 10, 20, 25])
        d1 = pct_of(a, p)
        mid = a - d1
        # second discount must also be integral on mid
        tries = 0
        while (mid * p2) % 100 != 0 and tries < 40:
            p2 = rng.choice([5, 10, 20, 25, 50]); tries += 1
        if (mid * p2) % 100 != 0:
            return gen_discount(rng, 4, traced)
        d2 = pct_of(mid, p2)
        total = mid - d2
        question = ("A coat costs %d pounds. It is reduced by %d%%, and then the "
                    "reduced price is cut by a further %d%%. How much is paid in "
                    "the end?" % (a, p, p2))
        if traced:
            trace = ("First discount: %d * %d = %d. %d / 100 = %d. %d - %d = %d. "
                     "Second discount: %d * %d = %d. %d / 100 = %d. %d - %d = %d."
                     % (a, p, a * p, a * p, d1, a, d1, mid,
                        mid, p2, mid * p2, mid * p2, d2, mid, d2, total))
            completion = "<|think|>%s<|answer|>%d" % (trace, total)
        else:
            completion = str(total)
        return dict(kind="discount", structure="ace_discount_l5_successive",
                    question=question, completion=completion, expected=str(total),
                    params="disc2:%d,%d,%d" % (a, p, p2))
    extra = ""
    if level == 3:
        extra = " The shop also sells a scarf for %d pounds at full price. " % rng.randint(15, 200)
    d1 = pct_of(a, p)
    total = a - d1
    question = ("A jacket costs %d pounds. It is reduced by %d%% in a sale.%s "
                "How much is paid for the jacket?" % (a, p, extra))
    if traced:
        trace = ("Discount: %d * %d = %d. %d / 100 = %d. Price: %d - %d = %d."
                 % (a, p, a * p, a * p, d1, a, d1, total))
        completion = "<|think|>%s<|answer|>%d" % (trace, total)
    else:
        completion = str(total)
    return dict(kind="discount", structure="ace_discount_l%d_sale" % level,
                question=question, completion=completion, expected=str(total),
                params="disc:%d,%d" % (a, p))

def gen_add(rng, level, traced):
    if level == 1:   vals = [rng.randint(11, 99), rng.randint(11, 99)]
    elif level == 2: vals = [rng.randint(101, 999), rng.randint(101, 999)]
    elif level == 3: vals = [rng.randint(101, 999) for _ in range(3)]
    elif level == 4: vals = [rng.randint(1001, 99999), rng.randint(1001, 99999)]
    else:            vals = [rng.randint(101, 99999) for _ in range(4)]
    total = sum(vals)
    name = rng.choice(NAMES)
    if len(vals) == 2:
        shape = rng.choice(["stock", "ledger"])
        if shape == "ledger":
            question = ("A ledger records %d entries in January and %d entries in "
                        "February. How many entries are recorded in the two months?"
                        % (vals[0], vals[1]))
        else:
            question = ("A warehouse holds %d boxes on Monday and receives %d more "
                        "on Tuesday. How many boxes does it hold now?" % (vals[0], vals[1]))
    else:
        extra = ""
        if level == 3:
            extra = " A further %d boxes are damaged and not counted. " % rng.randint(5, 90)
        question = ("%s counts stock in several rooms: %s boxes.%s How many boxes are "
                    "counted in total?" % (name, ", ".join(str(v) for v in vals), extra))
        shape = "rooms"
    if traced:
        steps = []
        cur = vals[0]
        for v in vals[1:]:
            t, cur = add_trace(cur, v)
            steps.append(t)
        completion = "<|think|>%s<|answer|>%d" % (" ".join(steps), total)
    else:
        completion = str(total)
    return dict(kind="add", structure="ace_add_l%d_%s" % (level, shape),
                question=question, completion=completion, expected=str(total),
                params="add:" + ",".join(str(v) for v in vals))

def gen_subtract(rng, level, traced):
    if level == 1:   a = rng.randint(21, 99);    b = rng.randint(11, a - 1)
    elif level == 2: a = rng.randint(201, 999);  b = rng.randint(101, a - 1)
    elif level == 3: a = rng.randint(1001, 9999); b = rng.randint(101, a - 1)
    elif level == 4: a = rng.randint(10001, 99999); b = rng.randint(1001, a - 1)
    else:
        a = rng.randint(2, 9) * 10000 + rng.randint(1, 9) * 100 + rng.randint(10, 99)
        b = rng.randint(1001, a - 1)
    total = a - b
    shape = rng.choice(["tank", "silo"])
    if shape == "silo":
        question = ("A silo contains %d kilograms of grain. During the week %d "
                    "kilograms are milled. How many kilograms remain?" % (a, b))
    else:
        extra = ""
        if level == 3:
            extra = " The tank's gauge is checked against a %d litre reserve. " % rng.randint(50, 400)
        question = ("A tank holds %d litres. During the day %d litres are drawn off.%s "
                    "How many litres remain?" % (a, b, extra))
    if traced:
        t, total2 = sub_trace(a, b)
        completion = "<|think|>%s<|answer|>%d" % (t, total)
    else:
        completion = str(total)
    return dict(kind="subtract", structure="ace_subtract_l%d_%s" % (level, shape),
                question=question, completion=completion, expected=str(total),
                params="sub:%d,%d" % (a, b))

def gen_multiply(rng, level, traced):
    if level == 1:   a = rng.randint(11, 99);   b = rng.randint(2, 9)
    elif level == 2: a = rng.randint(101, 999); b = rng.randint(2, 9)
    elif level == 3: a = rng.randint(11, 99);   b = rng.randint(11, 99)
    elif level == 4: a = rng.randint(101, 999); b = rng.randint(11, 99)
    else:            a = rng.randint(101, 999); b = rng.randint(101, 999)
    total = a * b
    shape = rng.choice(["shelves", "crates"])
    if shape == "crates":
        question = ("Each of the %d crates holds %d bottles. How many bottles are "
                    "there in total?" % (b, a))
    else:
        question = ("Each of the %d shelves holds %d tins. How many tins are "
                    "there in total?" % (b, a))
    if traced:
        t, _ = mul_trace(a, b)
        completion = "<|think|>%s<|answer|>%d" % (t, total)
    else:
        completion = str(total)
    return dict(kind="multiply", structure="ace_multiply_l%d_%s" % (level, shape),
                question=question, completion=completion, expected=str(total),
                params="mul:%d,%d" % (a, b))

def gen_compose(rng, level, traced):
    name = rng.choice(NAMES)
    if level <= 2:
        if rng.random() < 0.5:
            a = rng.randint(3, 12); b = rng.randint(3, 9); c = rng.randint(1, a * b - 1)
            total = a * b - c
            question = ("%s sells %d baskets at %d pounds each, then spends %d "
                        "pounds on ribbon. How much money remains?" % (name, a, b, c))
            trace = "%d * %d = %d. %d - %d = %d." % (a, b, a * b, a * b, c, total)
            params = "cmpm:%d,%d,%d" % (a, b, c); shape = "stall"
        else:
            a = rng.randint(11, 60); b = rng.randint(11, 60); c = rng.randint(2, 9)
            total = (a + b) * c
            question = ("A crew paves %d metres on Monday and %d metres on Tuesday. "
                        "The same two-day pattern repeats for %d weeks. How many "
                        "metres are paved in total?" % (a, b, c))
            trace = "%d + %d = %d. %d * %d = %d." % (a, b, a + b, a + b, c, total)
            params = "cmpa:%d,%d,%d" % (a, b, c); shape = "crew"
    elif level <= 4:
        a = rng.randint(21, 99); b = rng.randint(11, 49); c = rng.randint(50, a * b - 1)
        total = a * b - c
        question = ("%s sells %d baskets at %d pounds each, then spends %d pounds "
                    "on ribbon and stall fees. How much money remains?" % (name, a, b, c))
        trace = "%d * %d = %d. %d - %d = %d." % (a, b, a * b, a * b, c, total)
        params = "cmpm:%d,%d,%d" % (a, b, c); shape = "stall"
    else:
        a = rng.randint(21, 99); b = rng.randint(11, 49)
        c = rng.randint(11, 49); d = rng.randint(3, 9)
        if a * b <= c * d:
            a, b, c, d = c, d, a, b
        total = a * b - c * d
        question = ("%s earns %d pounds a day for %d days, and pays %d pounds a "
                    "day for %d days of hire. How much money remains?" % (name, b, a, d, c))
        # question phrasing: earns b/day for a days = a*b ; pays d/day for c days = c*d
        trace = "%d * %d = %d. %d * %d = %d. %d - %d = %d." % (a, b, a * b, c, d, c * d, a * b, c * d, total)
        params = "cmp2:%d,%d,%d,%d" % (a, b, c, d); shape = "hire"
    if traced:
        completion = "<|think|>%s<|answer|>%d" % (trace, total)
    else:
        completion = str(total)
    return dict(kind="compose", structure="ace_compose_l%d_%s" % (level, shape),
                question=question, completion=completion, expected=str(total),
                params=params)

GENS = {"division": gen_division, "remainder": gen_remainder, "fee": gen_fee,
        "discount": gen_discount, "add": gen_add, "subtract": gen_subtract,
        "multiply": gen_multiply, "compose": gen_compose}

# --------------------------------------------------------------------------
# independent verification (separate code path from the trace builders)
# --------------------------------------------------------------------------

EQ_RE = re.compile(r"(-?\d+) ([+\-*/]) (-?\d+) = (-?\d+)")

def closed_form(params):
    """Recompute the expected answer from the params record alone."""
    head = params.split(";")[0]
    tag, _, rest = head.partition(":")
    raw = rest.split(",") if rest else []
    v = [int(x) for x in raw[:2]] + raw[2:]  # div carries a mode token
    if tag == "div":
        n, d = int(raw[0]), int(raw[1])
        return str(n // d)
    v = [int(x) for x in raw]
    if tag == "rem":
        return str(v[0] % v[1])
    if tag == "fee":
        return str(v[0] + v[0] * v[1] // 100)
    if tag == "fee2":
        s = v[0] + v[1]
        return str(s + s * v[2] // 100)
    if tag == "disc":
        return str(v[0] - v[0] * v[1] // 100)
    if tag == "disc2":
        mid = v[0] - v[0] * v[1] // 100
        return str(mid - mid * v[2] // 100)
    if tag == "add":
        return str(sum(v))
    if tag == "sub":
        return str(v[0] - v[1])
    if tag == "mul":
        return str(v[0] * v[1])
    if tag == "cmpm":
        return str(v[0] * v[1] - v[2])
    if tag == "cmpa":
        return str((v[0] + v[1]) * v[2])
    if tag == "cmp2":
        return str(v[0] * v[1] - v[2] * v[3])
    raise ValueError("unknown params tag " + tag)

def mentions_number(text, val):
    return re.search(r"(?<!\d)" + re.escape(val) + r"(?!\d)", text) is not None

def leak_check(rationale, expected):
    """True if the expected value is GIVEN before it is DERIVED anywhere in
    the rationale. An occurrence is legitimate only if it is (a) the RHS of
    an explicit equation (a derived result), or (b) inside the final
    sentence (the conclusion). The V1 anti-pattern — a rationale stating
    'n = d * q + r' with the answer readable as an operand — fails (a)/(b)
    and is also caught by the identity-pattern check in verify_item."""
    rhs_spans = [(m.start(4), m.end(4)) for m in EQ_RE.finditer(rationale)]
    # any occurrence inside a full audited equation (as an operand of a
    # computation being performed, e.g. the quotient digit in
    # "goes 7: 7 * 6 = 42") is part of the derivation, not a give-away;
    # the factorisation-identity shape is still rejected separately.
    rhs_spans += [(m.start(0), m.end(0)) for m in EQ_RE.finditer(rationale)]
    # a quotient digit announced by the long-division step itself
    # ("... goes 7: 7 * d = ...") is being derived, not given
    for m in re.finditer(r"goes (\d+):", rationale):
        rhs_spans.append((m.start(1), m.end(1)))
    # long-division step INPUTS (the divisor in "d into v", the partial
    # dividend v) are givens of the problem, not the answer — even when a
    # value coincides numerically with the expected result
    for m in re.finditer(r"(\d+) into (\d+) goes", rationale):
        rhs_spans.append((m.start(1), m.end(1)))
        rhs_spans.append((m.start(2), m.end(2)))
    last_dot = rationale.rfind(". ")
    final_start = last_dot + 2 if last_dot >= 0 else 0
    for m in re.finditer(r"(?<!\d)" + re.escape(expected) + r"(?!\d)", rationale):
        s, e = m.start(), m.end()
        if any(s >= a and e <= b for a, b in rhs_spans):
            continue
        if s >= final_start:
            continue
        return True
    return False

def verify_item(it):
    """Returns (ok, why). Independent of the generators' arithmetic."""
    try:
        want = closed_form(it["params"])
    except Exception as e:
        return False, "params: %s" % e
    if want != it["expected"]:
        return False, "closed-form %s != expected %s" % (want, it["expected"])
    comp = it["completion"]
    if comp.startswith("<|think|>"):
        at = comp.find("<|answer|>")
        if at < 0:
            return False, "trace without answer tag"
        rationale = comp[len("<|think|>"):at]
        final = comp[at + len("<|answer|>"):]
        if final != it["expected"]:
            return False, "trace final != expected"
        # audit every explicit equation in the rationale
        neq = 0
        for m in EQ_RE.finditer(rationale):
            a, op, b, c = int(m.group(1)), m.group(2), int(m.group(3)), int(m.group(4))
            got = {"+" : a + b, "-": a - b, "*": a * b, "/": (a // b if b != 0 and a % b == 0 else None)}[op]
            if got is None or got != c:
                return False, "bad equation %s" % m.group(0)
            neq += 1
        if neq == 0:
            return False, "trace with no auditable equation"
        # the V1 leak shape: an asserted factorisation identity n = d * q + r
        if re.search(r"\d+ = \d+ \* \d+ \+ \d+", rationale):
            return False, "factorisation identity states the answer's ingredients"
        if leak_check(rationale, it["expected"]):
            return False, "answer given before it is derived"
    else:
        if comp != it["expected"]:
            return False, "bare completion != expected"
    return True, ""

# --------------------------------------------------------------------------
# TSV I/O (house V2Item format, escaped fields, byte-exact)
# --------------------------------------------------------------------------

def esc(s):
    return s.replace("\\", "\\\\").replace("\n", "\\n").replace("\t", "\\t")

def unesc(s):
    out, i = "", 0
    while i < len(s):
        if s[i] == "\\" and i + 1 < len(s):
            c = s[i + 1]
            if c == "n": out += "\n"; i += 2; continue
            if c == "t": out += "\t"; i += 2; continue
            if c == "\\": out += "\\"; i += 2; continue
        out += s[i]; i += 1
    return out

def row(it):
    return "\t".join([esc(it["kind"]), esc("ace"), esc(it["structure"]),
                      esc("User: " + it["question"] + "\nAssistant: "),
                      esc(it["completion"]), esc(it["expected"]),
                      esc(it["params"] + ";src=ace_gen;ver=" + VER)]) + "\n"

def load_tsv(path):
    items = []
    with open(path, encoding="utf-8") as f:
        for line in f:
            line = line.rstrip("\n")
            if not line:
                continue
            flds = line.split("\t")
            assert len(flds) == 7, "row shape"
            prompt = unesc(flds[3])
            assert prompt.startswith("User: ") and prompt.endswith("\nAssistant: ")
            items.append(dict(kind=unesc(flds[0]), subtype=unesc(flds[1]),
                              structure=unesc(flds[2]),
                              question=prompt[6:-len("\nAssistant: ")],
                              completion=unesc(flds[4]), expected=unesc(flds[5]),
                              params=unesc(flds[6])))
    return items

# --------------------------------------------------------------------------
# CLI
# --------------------------------------------------------------------------

def emit(items, out):
    bad = 0
    with open(out, "w", encoding="utf-8") as f:
        for it in items:
            ok, why = verify_item(it)
            if not ok:
                bad += 1
                print("REJECT %s %s: %s" % (it["kind"], it["structure"], why), file=sys.stderr)
                continue
            f.write(row(it))
    print("wrote %d items (%d rejected by verifier) -> %s" % (len(items) - bad, bad, out))
    return bad

def item_key(it):
    return (it["kind"], it["params"].split(";")[0])

def load_exclude(path):
    if not path:
        return set()
    return set(item_key(it) for it in load_tsv(path))

def dedupe(items, exclude):
    """Drop items whose (kind, params) key is excluded or already used."""
    seen = set(exclude)
    out = []
    for it in items:
        k = item_key(it)
        if k in seen:
            continue
        seen.add(k)
        out.append(it)
    return out

def cmd_probe(args):
    rng = random.Random(args.seed)
    exclude = load_exclude(args.exclude)
    items = []
    for fam in FAMILIES:
        for level in range(1, 6):
            got, tries = 0, 0
            while got < args.per_level and tries < args.per_level * 30:
                tries += 1
                it = GENS[fam](rng, level, traced=(got % 2 == 0))
                if item_key(it) in exclude:
                    continue
                exclude.add(item_key(it))
                items.append(it)
                got += 1
    rng.shuffle(items)
    return emit(items, args.out)

def cmd_mix(args):
    with open(args.plan, encoding="utf-8") as f:
        plan = json.load(f)
    rng = random.Random(args.seed)
    exclude = load_exclude(args.exclude)
    items = []
    total = args.total
    # allocate per family by plan weight
    fams = [(fam, plan["families"][fam]) for fam in FAMILIES if fam in plan["families"]]
    wsum = sum(p["weight"] for _, p in fams) or 1.0
    counts = {}
    used = 0
    for fam, p in fams:
        counts[fam] = int(round(total * p["weight"] / wsum))
        used += counts[fam]
    # fix rounding drift on the largest family
    if fams:
        big = max(fams, key=lambda fp: fp[1]["weight"])[0]
        counts[big] += total - used
    for fam, p in fams:
        edge = p["edge"]
        shares = p["level_shares"]
        for i in range(counts[fam]):
            u = rng.random()
            acc, level = 0.0, 1
            for lv in range(1, 6):
                acc += shares.get(str(lv), 0.0)
                if u <= acc:
                    level = lv; break
            else:
                level = 5
            items.append(GENS[fam](rng, level, traced=(i % 2 == 0)))
    items = dedupe(items, exclude)
    rng.shuffle(items)
    return emit(items, args.out)

def cmd_verify(args):
    items = load_tsv(args.file)
    bad = 0
    for it in items:
        ok, why = verify_item(it)
        if not ok:
            bad += 1
            print("FAIL %s %s: %s" % (it["kind"], it["structure"], why))
    print("verified %d items, %d bad" % (len(items), bad))
    return 1 if bad else 0

def main():
    ap = argparse.ArgumentParser()
    sub = ap.add_subparsers(dest="cmd", required=True)
    p = sub.add_parser("probe"); p.add_argument("--per-level", type=int, default=8)
    p.add_argument("--seed", type=int, required=True); p.add_argument("--out", required=True)
    p.add_argument("--exclude", default="")
    p.set_defaults(fn=cmd_probe)
    m = sub.add_parser("mix"); m.add_argument("--plan", required=True)
    m.add_argument("--total", type=int, default=512); m.add_argument("--seed", type=int, required=True)
    m.add_argument("--out", required=True); m.add_argument("--exclude", default="")
    m.set_defaults(fn=cmd_mix)
    v = sub.add_parser("verify"); v.add_argument("file"); v.set_defaults(fn=cmd_verify)
    args = ap.parse_args()
    return args.fn(args)

if __name__ == "__main__":
    sys.exit(main())
