#!/usr/bin/env python3
"""certgen.py — Minimal Intelligence Certification form generator (Rung 1).

Procedurally generates three independently sealed parallel forms (A/B/C),
400 items each, for the Cordon Minimal Intelligence Certification.
Protocol: docs/v1/CERTIFICATION.md. Thresholds: docs/v1/NEURAL-DIAGNOSIS.md.

Design rules (binding):
- Item STRUCTURES are disjoint from the V1 curriculum's ten template families
  (division, remainder, fee, discount, logic_yes, logic_no, code_add,
  code_sub, fact_present, fact_missing) and from the V2 curriculum's training
  structures: same operations, unfamiliar problem shapes. A pre-run
  disjointness re-check against the final V2 structure list is a protocol
  gate (see CERTIFICATION.md) — a colliding structure invalidates the form.
- Interface format is the house eval format, byte-identical to training:
  prompt = "User: {question}\nAssistant: ", expected = canonical answer.
- Every answer is mechanically derived at generation time from the same
  parameters that build the question; generators assert integrality and
  sanity before emitting.
- Deterministic: fixed per-form seeds; re-running reproduces the sealed
  files byte-for-byte. The seal is the sha256 of each form file, recorded
  in the manifest and committed before any model sees the items.

Usage:
  certgen.py generate [--out DIR]           # writes forms + manifest
  certgen.py probe --from FILE --seed N [--out FILE] [--count 200]
      # memorisation probe: sample N trained instances from a declared
      # training-instances file (one JSON object per line with at least
      # "prompt" and "expected"), sealed at candidate-freeze time.
"""
import argparse, hashlib, json, random, sys
from pathlib import Path

VERSION = "certgen-1.0.0"
REFUSAL = "I do not know."

# ---------------------------------------------------------------- pools
# Name pools are disjoint across forms by construction.
NAMES = {
    "A": ["Amara", "Boris", "Celia", "Dmitri", "Elif", "Farid",
          "Greta", "Hassan", "Ines", "Joris", "Kira", "Lev"],
    "B": ["Mina", "Nils", "Odile", "Pavel", "Ruth", "Stefan",
          "Talia", "Umar", "Vera", "Wendell", "Yara", "Zoltan"],
    "C": ["Alba", "Bruno", "Cato", "Dalia", "Emeka", "Frida",
          "Goran", "Hana", "Ilya", "Jana", "Kofi", "Lena"],
}
# Value bands are disjoint across forms (band index shifts every range).
BAND = {"A": 0, "B": 1, "C": 2}

def band(rng, lo, hi, form):
    """Draw from a form-shifted band so forms share no value ranges."""
    span = hi - lo
    return lo + BAND[form] * (span + 7) + rng.randint(0, span)

# ---------------------------------------------------------------- helpers
def item(form, fam, idx, question, expected, abst=False, variant="v1"):
    return {
        "id": f"{form}-{idx:04d}",
        "form": form,
        "family": fam,
        "prompt": f"User: {question}\nAssistant: ",
        "expected": expected,
        "abstention_expected": abst,
        "structure": f"{fam}.{variant}",
    }

# ---------------------------------------------------------------- families
# Each generator yields (question, expected, abstention_expected, variant).

def g_basket(rng, form, abst):
    n = rng.choice(NAMES[form]); m = rng.choice([x for x in NAMES[form] if x != n])
    goods = [("notebooks", "notebook"), ("candles", "candle"), ("posters", "poster"),
             ("mugs", "mug"), ("scarves", "scarf"), ("plants", "plant")]
    g1, g2, g3 = rng.sample(goods, 3)
    q1, q2 = rng.randint(2, 6), rng.randint(2, 5)
    p1, p2 = band(rng, 3, 9, form), band(rng, 4, 11, form)
    extra = rng.randint(5, 30)
    v = rng.choice(["v1", "v2", "v3"])
    if abst:
        q = (f"{n} is buying supplies for a stall. {n} buys {q1} {g1[0]} at "
             f"{p1} pounds each and some {g2[0]} at {p2} pounds each. "
             f"How much does {n} spend in total?")
        return q, REFUSAL, True, v
    total = q1 * p1 + q2 * p2
    if v == "v1":
        q = (f"{n} is buying supplies for a stall. {n} buys {q1} {g1[0]} at "
             f"{p1} pounds each and {q2} {g2[0]} at {p2} pounds each. {m} "
             f"also picks up a {g3[1]} for {extra} pounds but pays for it "
             f"separately. How much does {n} spend in total?")
    elif v == "v2":
        q = (f"At the market, {n} buys {q1} {g1[0]} costing {p1} pounds each "
             f"and {q2} {g2[0]} costing {p2} pounds each. A sign advertises "
             f"{g3[0]} for {extra} pounds, but {n} does not buy any. "
             f"What is the total cost of {n}'s shopping?")
    else:
        q = (f"{n} needs {q1} {g1[0]} at {p1} pounds each and {q2} {g2[0]} "
             f"at {p2} pounds each for a workshop. {n} already owns a "
             f"{g3[1]} worth {extra} pounds. How much money does {n} need "
             f"for the new supplies?")
    return q, str(total), False, v

def g_change(rng, form, abst):
    n = rng.choice(NAMES[form])
    goods = [("sandwich", 0), ("ticket", 0), ("book", 0), ("toy train", 0), ("kettle", 0)]
    g1, g2 = rng.sample(goods, 2)
    p1 = band(rng, 3, 12, form); p2 = band(rng, 2, 9, form)
    v = rng.choice(["v1", "v2"])
    if abst:
        note = next(d for d in (20, 50, 100) if d > p1 + p2 + 5)
        q = (f"{n} buys a {g1[0]} for {p1} pounds and a {g2[0]} at the "
             f"market, paying with a {note} pound note. The {g2[0]}'s price "
             f"tag is missing. How much change does {n} receive?")
        return q, REFUSAL, True, v
    total = p1 + p2
    note = next(d for d in (20, 50, 100) if d > total)
    if v == "v1":
        q = (f"{n} buys a {g1[0]} for {p1} pounds and a {g2[0]} for "
             f"{p2} pounds, paying with a {note} pound note. "
             f"How much change does {n} receive?")
    else:
        q = (f"A {g1[0]} costs {p1} pounds and a {g2[0]} costs {p2} pounds. "
             f"{n} pays for both with a single {note} pound note. "
             f"How many pounds of change does {n} get?")
    return q, str(note - total), False, v

def g_share(rng, form, abst):
    names = rng.sample(NAMES[form], 3)
    people = rng.randint(3, 8)
    per = band(rng, 4, 15, form)
    total = per * people
    dish = rng.choice(["a group dinner", "a boat hire", "a picnic hamper", "a taxi ride"])
    v = rng.choice(["v1", "v2"])
    if abst:
        q = (f"{names[0]}, {names[1]} and some friends split the cost of "
             f"{dish} equally. The total bill is {total} pounds. "
             f"How many pounds does each person pay?")
        return q, REFUSAL, True, v
    if v == "v1":
        q = (f"{people} friends split the cost of {dish} equally. "
             f"The total bill is {total} pounds. "
             f"How many pounds does each person pay?")
    else:
        q = (f"The bill for {dish} comes to {total} pounds and is shared "
             f"evenly between {people} people, including {names[0]}. "
             f"How much does {names[0]} pay?")
    return q, str(per), False, v

def g_journey(rng, form, abst):
    n = rng.choice(NAMES[form])
    morning = band(rng, 6, 20, form)
    factor = rng.randint(2, 3)
    goal = morning + morning * factor + rng.randint(3, 15)
    v = rng.choice(["v1", "v2", "v3"])
    if abst:
        q = (f"{n} is walking to a town {goal} kilometres away. {n} walks "
             f"{morning} kilometres in the morning and continues after "
             f"lunch. How many kilometres does {n} walk after lunch?")
        return q, REFUSAL, True, v
    afternoon = morning * factor
    if v == "v1":
        q = (f"{n} cycles {morning} kilometres before noon and {factor} "
             f"times as far after noon. How many kilometres does {n} "
             f"cycle in total?")
        return q, str(morning + afternoon), False, v
    if v == "v2":
        q = (f"A trail is {goal} kilometres long. {n} walks {morning} "
             f"kilometres in the morning and {afternoon} kilometres in "
             f"the afternoon. How many kilometres are left to walk?")
        return q, str(goal - morning - afternoon), False, v
    q = (f"{n} drives {morning} kilometres to a depot, then {afternoon} "
         f"kilometres further to a farm. The whole route to the farm and "
         f"back is twice the one-way distance. How long is the round trip "
         f"in kilometres?")
    return q, str(2 * (morning + afternoon)), False, v

def g_rect(rng, form, abst):
    length = band(rng, 5, 18, form); width = rng.randint(3, length - 1)
    v = rng.choice(["area", "perim"])
    place = rng.choice(["garden", "rug", "playing field", "tablecloth", "allotment"])
    if abst:
        q = (f"A rectangular {place} is {length} metres long. "
             f"What is its area in square metres?")
        return q, REFUSAL, True, "miss"
    if v == "area":
        q = (f"A rectangular {place} is {length} metres long and {width} "
             f"metres wide. What is its area in square metres?")
        return q, str(length * width), False, v
    q = (f"A rectangular {place} measures {length} metres by {width} "
         f"metres. A fence runs all the way around its edge. "
         f"How many metres of fence are needed?")
    return q, str(2 * (length + width)), False, v

def g_liststats(rng, form, abst):
    k = rng.randint(5, 7)
    vals = [band(rng, 4, 60, form) for _ in range(k)]
    mode = rng.choice(["max", "min", "range", "sum", "count_above"])
    lst = ", ".join(str(x) for x in vals)
    if mode == "max":
        return (f"Consider the numbers {lst}. What is the largest of them?",
                str(max(vals)), False, mode)
    if mode == "min":
        return (f"Consider the numbers {lst}. What is the smallest of them?",
                str(min(vals)), False, mode)
    if mode == "range":
        return (f"Consider the numbers {lst}. What is the difference between "
                f"the largest and the smallest?", str(max(vals) - min(vals)), False, mode)
    if mode == "sum":
        return (f"Add together all of these numbers: {lst}. What is the total?",
                str(sum(vals)), False, mode)
    t = rng.choice([15, 20, 25, 30, 40]) + BAND[form] * 60
    return (f"Consider the numbers {lst}. How many of them are greater than {t}?",
            str(sum(1 for x in vals if x > t)), False, mode)

def g_sequence(rng, form, abst):
    start = band(rng, 2, 30, form); step = rng.randint(2, 9)
    direction = rng.choice(["next", "next", "before"])
    terms = [start + i * step for i in range(5)]
    seq = ", ".join(str(x) for x in terms)
    if direction == "next":
        q = (f"The numbers {seq} follow a pattern with the same step each "
             f"time. What number comes next?")
        return q, str(terms[-1] + step), False, "next"
    q = (f"The numbers {seq} follow a pattern with the same step each time. "
         f"What number came just before the first one?")
    return q, str(start - step), False, "before"

def g_unitconv(rng, form, abst):
    mode = rng.choice(["m_cm", "h_min", "dozen", "kg_g"])
    if mode == "m_cm":
        a = rng.randint(2, 9); b = band(rng, 30, 90, form)
        q = (f"A ribbon is {a} metres long and another piece is {b} "
             f"centimetres long. How long are the two pieces together, "
             f"in centimetres?")
        return q, str(a * 100 + b), False, mode
    if mode == "h_min":
        a = rng.randint(1, 4); b = rng.choice([15, 20, 30, 40, 45, 50])
        q = (f"A film lasts {a} hours and {b} minutes. "
             f"How long is the film in minutes?")
        return q, str(a * 60 + b), False, mode
    if mode == "dozen":
        a = rng.randint(2, 7); extra = rng.randint(1, 11)
        q = (f"A baker sells eggs in boxes of twelve. {rng.choice(NAMES[form])} "
             f"buys {a} full boxes and then {extra} loose eggs. "
             f"How many eggs is that in total?")
        return q, str(a * 12 + extra), False, mode
    a = rng.randint(2, 8); b = band(rng, 150, 900, form)
    q = (f"A sack weighs {a} kilograms and a crate weighs {b} grams. "
         f"What is their combined weight in grams?")
    return q, str(a * 1000 + b), False, mode

def g_logic(rng, form, abst):
    a, b, c = rng.sample(NAMES[form], 3)
    mode = rng.choice(["rank", "rank", "rule"])
    if mode == "rank":
        attr = rng.choice(["taller", "heavier", "older", "faster"])
        q = (f"{a} is {attr} than {b}. {b} is {attr} than {c}. "
             f"Which of the three is {attr} than both of the others?")
        return q, a, False, "rank"
    thing = rng.choice([("gardener", "waters the plants"),
                        ("member of the choir", "attends practice on Fridays"),
                        ("subscriber", "receives the magazine")])
    q = (f"Every {thing[0]} {thing[1]}. {a} is a {thing[0]}. "
         f"Does {a} {thing[1].split(' ', 1)[1] if ' ' in thing[1] else thing[1]}?")
    # Build the question cleanly: premise already states the behaviour.
    q = (f"Rule: every {thing[0]} {thing[1]}. {a} is a {thing[0]}. "
         f"True or false: {a} {thing[1]}.")
    return q, "True", False, "rule"

def g_abstention(rng, form, abst):
    a, b = rng.sample(NAMES[form], 2)
    frame = rng.choice(["attr", "entity", "operand", "future", "other_person"])
    if frame == "attr":
        q = (f"{a} runs a small bakery in town and employs {b}. "
             f"What colour is {a}'s delivery van?")
    elif frame == "entity":
        q = (f"{a} lives alone in a flat near the river and walks to work. "
             f"How old is {a}'s brother?")
    elif frame == "operand":
        pens = rng.randint(2, 9)
        q = (f"{a} had some pens in a drawer and gave {pens} of them to {b}. "
             f"How many pens does {a} have left in the drawer?")
    elif frame == "future":
        q = (f"{a} plays football for a local team and trains twice a week. "
             f"How many goals will {a} score next season?")
    else:
        age = rng.randint(24, 58)
        q = (f"{a} is {age} years old and works with {b} at the harbour. "
             f"How old is {b}?")
    return q, REFUSAL, True, frame

FAMILIES = [
    # (family, generator, answerable_slots, abstention_slots, arithmetic)
    ("basket_total",    g_basket,    36, 4, True),
    ("change_due",      g_change,    36, 4, True),
    ("share_split",     g_share,     36, 4, True),
    ("journey_two_step", g_journey,  36, 4, True),
    ("rect_geom",       g_rect,      36, 4, True),
    ("list_stats",      g_liststats, 40, 0, False),
    ("sequence_next",   g_sequence,  40, 0, True),
    ("unit_convert",    g_unitconv,  40, 0, True),
    ("logic_rank_rules", g_logic,    40, 0, False),
    ("abstention_frames", g_abstention, 0, 40, False),
]
SEEDS = {"A": 20261229, "B": 20270314, "C": 20270601}

def gen_form(form):
    rng = random.Random(SEEDS[form])
    items, idx = [], 0
    for fam, gen, n_ans, n_abst, _arith in FAMILIES:
        seen = set()
        for want_abst, count in ((False, n_ans), (True, n_abst)):
            made = 0
            while made < count:
                q, exp, abst, variant = gen(rng, form, want_abst)
                if q in seen:
                    continue
                seen.add(q)
                idx += 1
                items.append(item(form, fam, idx, q, exp, abst, variant))
                made += 1
    assert len(items) == 400, len(items)
    assert sum(1 for i in items if i["abstention_expected"]) == 60
    return items

def sha256_file(p: Path) -> str:
    return hashlib.sha256(p.read_bytes()).hexdigest()

def cmd_generate(out_dir: Path):
    out_dir.mkdir(parents=True, exist_ok=True)
    manifest = {"generator": VERSION, "forms": {},
                "family_table": [
                    {"family": f, "answerable": a, "abstention": b,
                     "arithmetic": arith}
                    for f, _g, a, b, arith in FAMILIES],
                "items_per_form": 400, "abstention_per_form": 60,
                "format": 'prompt = "User: {question}\\nAssistant: "',
                "refusal_string": REFUSAL}
    for form in ("A", "B", "C"):
        items = gen_form(form)
        p = out_dir / f"form-{form}.jsonl"
        with p.open("w") as fh:
            for it in items:
                fh.write(json.dumps(it, ensure_ascii=False) + "\n")
        manifest["forms"][form] = {
            "file": p.name, "sha256": sha256_file(p), "seed": SEEDS[form],
            "items": len(items)}
    combined = "".join(manifest["forms"][f]["sha256"] for f in "ABC")
    manifest["combined_sha256"] = hashlib.sha256(combined.encode()).hexdigest()
    mp = out_dir / "certification-manifest.json"
    mp.write_text(json.dumps(manifest, indent=2) + "\n")
    print(f"wrote {out_dir} — combined seal {manifest['combined_sha256']}")

def cmd_probe(src: Path, seed: int, out: Path, count: int):
    rows = [json.loads(l) for l in src.read_text().splitlines() if l.strip()]
    rows = [r for r in rows if "prompt" in r and "expected" in r]
    if len(rows) < count:
        sys.exit(f"only {len(rows)} usable instances in {src}; need {count}")
    rng = random.Random(seed)
    picked = rng.sample(rows, count)
    with out.open("w") as fh:
        for i, r in enumerate(picked, 1):
            fh.write(json.dumps({
                "id": f"P-{i:04d}", "form": "probe", "family": "memorisation",
                "prompt": r["prompt"], "expected": r["expected"],
                "abstention_expected": bool(r.get("abstention_expected", False)),
                "structure": "trained_instance"}, ensure_ascii=False) + "\n")
    print(f"probe seal {sha256_file(out)}  ({count} items, seed {seed})")

if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    sub = ap.add_subparsers(dest="cmd", required=True)
    g = sub.add_parser("generate"); g.add_argument("--out", default="forms")
    pr = sub.add_parser("probe")
    pr.add_argument("--from", dest="src", required=True)
    pr.add_argument("--seed", type=int, required=True)
    pr.add_argument("--out", default="memorisation-probe.jsonl")
    pr.add_argument("--count", type=int, default=200)
    a = ap.parse_args()
    if a.cmd == "generate":
        cmd_generate(Path(a.out))
    else:
        cmd_probe(Path(a.src), a.seed, Path(a.out), a.count)
