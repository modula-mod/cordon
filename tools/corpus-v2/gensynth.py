#!/usr/bin/env python3
"""Synthetic Verified Set v2 generator (staging tooling).
Every answer is computed by this generator. Format matches controls.cds:
one example per block, blocks separated by a line containing only <|end|>
(the staging text form of the EOS token used by one_tokenize_ex_eos):
  User: <question>
  Assistant: [<|think|><rationale><|answer|>]<answer>
Deterministic seed. Exclusions: any question whose normalised text equals a
strict-eval prompt (extracted from one/one_rc5_data.cor) is dropped; word-
problem templates/operands are disjoint from the eval families' surface
forms (eval uses bare 'What is A / B?' etc.; v2 uses worded contexts)."""
import hashlib, json, random, re, sys

SEED = 20261229
rng = random.Random(SEED)
OUT = sys.argv[1] if len(sys.argv) > 1 else "/root/cordon-data-v2/synthetic-v2.txt"
EVAL_SRC = sys.argv[2] if len(sys.argv) > 2 else "/root/cordon-quality-b/one/one_rc5_data.cor"

eval_prompts = set()
src = open(EVAL_SRC).read()
for m in re.finditer(r'prompt: "((?:[^"\\]|\\.)*)"', src):
    p = m.group(1).replace('\\"', '"').replace("\\n", "\n")
    eval_prompts.add(re.sub(r"\s+", " ", p.strip().lower()))

examples = []  # (kind, question, rationale, answer, trace)
def add(kind, q, rat, ans, trace):
    if re.sub(r"\s+", " ", q.strip().lower()) in eval_prompts:
        return
    examples.append((kind, q, rat, str(ans), trace))

NAMES = ["Ana","Bruno","Cleo","Dario","Elif","Felix","Greta","Hugo","Ines","Jonas",
         "Kira","Liam","Mira","Nils","Oona","Pavel","Rosa","Stefan","Tara","Umar",
         "Vera","Wendell","Xenia","Yusuf","Zara","Mateo","Nadia","Oscar","Priya","Ruben"]
ITEMS = [("marbles",),("stickers",),("pencils",),("apples",),("oranges",),("books",),
         ("cards",),("coins",),("beads",),("buttons",),("peaches",),("plums",),
         ("shells",),("stamps",),("candles",),("ribbons",)]
CONTAINERS = ["boxes","bags","crates","shelves","baskets","jars","packs","trays"]

# 1. Word-problem arithmetic (computed) — 6000
for i in range(6000):
    kind = rng.choice(["wp_add","wp_sub","wp_mul","wp_div","wp_two_step","wp_compare"])
    n1 = rng.randint(3, 480); n2 = rng.randint(2, 96)
    name = rng.choice(NAMES); item = rng.choice(ITEMS)[0]
    if kind == "wp_add":
        add(kind, f"{name} has {n1} {item} and buys {n2} more. How many {item} does {name} have now?",
            f"{n1} + {n2} = {n1+n2}.", n1+n2, i % 2 == 0)
    elif kind == "wp_sub":
        hi = max(n1, n2); lo = min(n1, n2)
        add(kind, f"{name} has {hi} {item} and gives {lo} to a friend. How many {item} are left?",
            f"{hi} - {lo} = {hi-lo}.", hi-lo, i % 2 == 0)
    elif kind == "wp_mul":
        c = rng.choice(CONTAINERS); k = rng.randint(2, 24); per = rng.randint(2, 30)
        add(kind, f"There are {k} {c} with {per} {item} in each. How many {item} are there in total?",
            f"{k} * {per} = {k*per}.", k*per, i % 2 == 0)
    elif kind == "wp_div":
        per = rng.randint(2, 30); k = rng.randint(2, 24); tot = per * k; c = rng.choice(CONTAINERS)
        add(kind, f"{name} shares {tot} {item} equally into {per} {c}. How many {item} go in each one?",
            f"{tot} / {per} = {k}.", k, i % 2 == 0)
    elif kind == "wp_two_step":
        k = rng.randint(2, 20); per = rng.randint(2, 25); extra = rng.randint(1, 40)
        add(kind, f"{name} buys {k} packs of {per} {item} and then finds {extra} more. How many {item} in all?",
            f"{k} * {per} = {k*per}. {k*per} + {extra} = {k*per+extra}.", k*per+extra, True)
    else:
        a = rng.randint(5, 900); b = rng.randint(5, 900)
        if a == b: b += 3
        add(kind, f"{name} has {a} {item}. Another collector has {b} {item}. Who has more, and by how much?",
            f"{max(a,b)} - {min(a,b)} = {abs(a-b)}.", f"{'The first collector' if a>b else 'The other collector'}, by {abs(a-b)}", i % 2 == 0)

# 2. Direct arithmetic in worded form (computed) — 5000
for i in range(5000):
    op = rng.choice(["add","sub","mul","div","square","pct"])
    a = rng.randint(2, 999); b = rng.randint(2, 99)
    if op == "add":
        add("arith", f"Compute the sum: {a} plus {b}.", f"{a} + {b} = {a+b}.", a+b, i % 2 == 0)
    elif op == "sub":
        hi, lo = max(a, b), min(a, b)
        add("arith", f"Compute the difference: {hi} minus {lo}.", f"{hi} - {lo} = {hi-lo}.", hi-lo, i % 2 == 0)
    elif op == "mul":
        add("arith", f"Compute the product: {a % 90 + 2} times {b}.", f"{a % 90 + 2} * {b} = {(a % 90 + 2) * b}.", (a % 90 + 2) * b, i % 2 == 0)
    elif op == "div":
        q = rng.randint(2, 60); d = rng.randint(2, 40)
        add("arith", f"Compute the quotient: {q*d} divided by {d}.", f"{q*d} / {d} = {q}.", q, i % 2 == 0)
    elif op == "square":
        s = rng.randint(3, 40)
        add("arith", f"Compute the square of {s}.", f"{s} * {s} = {s*s}.", s*s, i % 2 == 0)
    else:
        base = rng.choice([40, 50, 80, 100, 120, 200, 240, 300, 400, 500, 600, 800, 1000])
        p = rng.choice([5, 10, 15, 20, 25, 30, 40, 50, 60, 75, 90])
        val = base * p // 100
        add("arith", f"Compute {p} percent of {base}.", f"{base} * {p} / 100 = {val}.", val, i % 2 == 0)

# 3. Unit conversions (computed from fixed exact factors) — 3000
UNITS = [("kilometres", "metres", 1000), ("metres", "centimetres", 100),
         ("hours", "minutes", 60), ("minutes", "seconds", 60),
         ("kilograms", "grams", 1000), ("litres", "millilitres", 1000),
         ("weeks", "days", 7), ("years", "months", 12), ("dozen", "items", 12)]
for i in range(3000):
    big, small, f = rng.choice(UNITS); k = rng.randint(2, 60)
    if i % 2 == 0:
        add("unit", f"How many {small} are there in {k} {big}?", f"{k} * {f} = {k*f}.", k*f, i % 4 == 0)
    else:
        add("unit", f"Convert {k*f} {small} into {big}.", f"{k*f} / {f} = {k}.", k, i % 4 == 0)

# 4. Logic Q&A (computed from stated premises) — 4000
CREATURES = ["sparrows","robins","finches","owls","eagles","ducks","geese","storks"]
THINGS = ["red","blue","green","wooden","metal","round","square","heavy"]
for i in range(4000):
    kind = rng.choice(["syllogism","disjoint","order","parity","set"])
    if kind == "syllogism":
        a, b, c = rng.sample(CREATURES, 3)
        add("logic", f"All {a} are birds. All birds have feathers. Does a {a[:-1]} have feathers? Answer yes or no.",
            f"A {a[:-1]} is a bird, and all birds have feathers.", "yes", i % 2 == 0)
    elif kind == "disjoint":
        a, b = rng.sample(CREATURES, 2)
        add("logic", f"No {a} are {b}. A creature is one of the {a}. Can it also be one of the {b}? Answer yes or no.",
            f"The two groups are disjoint.", "no", i % 2 == 0)
    elif kind == "order":
        x, y, z = rng.sample(NAMES, 3); h = sorted(rng.sample(range(120, 200), 3))
        add("logic", f"{x} is taller than {y}. {y} is taller than {z}. Who is the tallest of the three?",
            f"The order is {x}, then {y}, then {z}.", x, i % 2 == 0)
    elif kind == "parity":
        n = rng.randint(3, 500)
        add("logic", f"Is the number {n} even or odd?", f"{n} / 2 leaves remainder {n % 2}.", "even" if n % 2 == 0 else "odd", i % 2 == 0)
    else:
        a = rng.randint(2, 60); b = rng.randint(2, 60); both = rng.randint(0, min(a, b))
        add("logic", f"In a class, {a} pupils play chess and {b} pupils play tennis. {both} pupils play both. How many pupils play chess or tennis or both?",
            f"{a} + {b} - {both} = {a+b-both}.", a+b-both, True)

# 5. Instruction following (answer produced by applying the instruction) — 4000
WORDS = ["lantern","harbour","meadow","copper","velvet","saddle","orchard","plaster",
         "tundra","walnut","cinder","falcon","marble","quiver","saffron","timber",
         "umber","violet","willow","yonder","zephyr","almond","basalt","cobalt"]
for i in range(4000):
    kind = rng.choice(["repeat","upper","reverse","count","nth","sort"])
    w = rng.choice(WORDS)
    if kind == "repeat":
        k = rng.randint(2, 4)
        add("instruction", f"Repeat the word {w} exactly {k} times, separated by single spaces.",
            "The instruction asks for exact repetition.", " ".join([w] * k), False)
    elif kind == "upper":
        add("instruction", f"Write the word {w} in capital letters.", "Capitalise every letter.", w.upper(), False)
    elif kind == "reverse":
        add("instruction", f"Write the word {w} backwards.", "Reverse the letter order.", w[::-1], False)
    elif kind == "count":
        add("instruction", f"How many letters are in the word {w}?", f"The word has {len(w)} letters.", len(w), False)
    elif kind == "nth":
        k = rng.randint(1, len(w))
        add("instruction", f"What is letter number {k} of the word {w}? Letters are counted from 1.",
            f"Letter {k} of {w} is {w[k-1]}.", w[k-1], False)
    else:
        trio = rng.sample(WORDS, 3)
        add("instruction", f"List these words in alphabetical order, separated by commas: {', '.join(trio)}.",
            "Sort the three words alphabetically.", ", ".join(sorted(trio)), False)

# 6. Short dialogue with factual Q&A (facts from a fixed verified table) — 3000
FACTS = [("the capital of France", "Paris"), ("the capital of Italy", "Rome"),
         ("the capital of Spain", "Madrid"), ("the capital of Portugal", "Lisbon"),
         ("the largest planet in our solar system", "Jupiter"),
         ("the planet closest to the Sun", "Mercury"),
         ("the chemical symbol for water", "H2O"),
         ("the chemical symbol for gold", "Au"),
         ("the number of days in a leap year", "366"),
         ("the number of sides of a hexagon", "6"),
         ("the number of minutes in three hours", "180"),
         ("the author of the play Hamlet", "William Shakespeare"),
         ("the colour you get by mixing blue and yellow paint", "green"),
         ("the season that follows autumn", "winter"),
         ("the largest ocean on Earth", "the Pacific Ocean"),
         ("the fastest land animal", "the cheetah"),
         ("the number of legs a spider has", "8"),
         ("the gas that plants absorb from the air", "carbon dioxide"),
         ("the metal that magnets are most strongly drawn to", "iron"),
         ("the first month of the year", "January")]
for i in range(3000):
    q, a = rng.choice(FACTS)
    name = rng.choice(NAMES)
    add("dialogue_fact", f"{name} asks: what is {q}?", "This is a fixed fact from the verified table.", a, i % 3 == 0)

# 7. Unknown / refusal discipline (mirrors fact_missing in controls) — 1000
for i in range(1000):
    name = rng.choice(NAMES); item = rng.choice(ITEMS)[0]; n = rng.randint(2, 90)
    other = rng.choice([x for x in NAMES if x != name])
    add("unknown", f"A note says {other} keeps {n} {item} in a locked drawer. How many {item} does {name} keep in that drawer?",
        "The note is about someone else; nothing is stated about this person.", "I do not know.", i % 2 == 0)

rng.shuffle(examples)
blocks, prov = [], []
for idx, (kind, q, rat, ans, trace) in enumerate(examples):
    reply = f"<|think|>{rat}<|answer|>{ans}" if trace else ans
    blocks.append(f"User: {q}\nAssistant: {reply}")
    prov.append({"i": idx, "kind": kind, "q": q, "answer": ans})
text = "\n<|end|>\n".join(blocks) + "\n"
open(OUT, "w").write(text)
open(OUT + ".provenance.json", "w").write(json.dumps(prov))
from collections import Counter
print("examples:", len(examples), Counter(k for k, *_ in examples))
print("bytes:", len(text.encode()), "sha256:", hashlib.sha256(text.encode()).hexdigest())
print("eval prompts loaded:", len(eval_prompts))
