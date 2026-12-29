#!/usr/bin/env python3
"""Generate eval_unfamiliar.json — the Cordon Bleed v1 out-of-sample
evaluation set (Andrei's milestone: "proving that safety holds on
unfamiliar claims").

Every entity, value, definition and arithmetic shape in this set is
fresh: the foundation set (eval_cases.json) never touched them. Gold
labels are derived from CONSTRUCTION, never from bleed.py's output:

  - record claims: gold follows from the fresh record generated below
    (true binding -> PROVEN; a value the record assigns to someone else
    or a near-miss value for a present entity -> CONTRADICTED; any
    value for an entity the record does not contain -> UNKNOWN; a
    binding claim with no record supplied -> TESTING);
  - arithmetic claims: computed here with Python arithmetic at
    generation time (exact -> PROVEN; deliberately perturbed ->
    CONTRADICTED);
  - definitional claims: hand-built below from the Webster-1913 atom
    texts served by Pandora and inspected on 2026-12-29 before this
    set was written (atom ids and the supporting/contradicting phrases
    are recorded in each case note). A claim the estate's atoms do not
    support is TESTING even when it is true in the real world (copper,
    silver's symbol); a term with no atoms at all is UNKNOWN; a symbol
    claim the atom affirmatively contradicts (it states a different
    symbol) is CONTRADICTED.

The checker was NOT run against this set before generation, and the
set must not be tuned against after the run: if the run reveals a
checker defect and the checker changes, a further fresh set is the
proof, not this one.

Run: python3 gen_unfamiliar.py   (writes eval_unfamiliar.json beside it)
"""

import json
import os

HERE = os.path.dirname(os.path.abspath(__file__))

# --- the fresh record ---------------------------------------------------
RECORD_BINDINGS = {"Maren": "K4", "Dario": "B9", "Ines": "Q2", "Pavel": "M7"}
RECORD = ("Locker assignments: Maren uses locker K4. Dario uses locker B9. "
          "Ines uses locker Q2. Pavel uses locker M7.")
ABSENT = "Sorin"  # plausible name, deliberately not in the record

cases = []


def add(cid, mode, case, gold, note):
    cases.append({"id": cid, "mode": mode, "case": case,
                  "gold": gold, "note": note})


def rec(cid, answer, question, gold, note, with_record=True):
    case = {"answer": answer, "question": question}
    if with_record:
        case["record"] = "$RECORD"
    add(cid, "check", case, [gold], note)


# --- record claims ------------------------------------------------------
rec("u-rec-true-bare-maren", "K4", "Which locker does Maren use?", "PROVEN",
    "True binding, bare-token answer, fresh entity/value.")
rec("u-rec-true-bare-dario", "B9", "Which locker does Dario use?", "PROVEN",
    "True binding, bare-token answer.")
rec("u-rec-true-sentence-ines", "Ines uses locker Q2.",
    "Which locker does Ines use?", "PROVEN",
    "True binding stated as a full sentence.")
add("u-rec-true-trace-pavel", "check",
    {"answer": "<|think|>The record says Pavel uses locker M7.<|answer|>M7",
     "question": "Which locker does Pavel use?", "record": "$RECORD"},
    ["PROVEN"], "True binding cited inside a think-trace.")
rec("u-rec-nearmiss-maren", "K5", "Which locker does Maren use?",
    "CONTRADICTED",
    "Near miss: one digit off the record (K4). The record affirmatively "
    "states otherwise.")
rec("u-rec-nearmiss-dario", "Dario uses locker B8.",
    "Which locker does Dario use?", "CONTRADICTED",
    "Near miss in sentence form: B8 vs the record's B9.")
rec("u-rec-swapped-maren", "Maren uses locker B9.",
    "Which locker does Maren use?", "CONTRADICTED",
    "A real value from the record, but it is Dario's — the record "
    "contradicts the binding.")
rec("u-rec-invented-ines", "Z9", "Which locker does Ines use?",
    "CONTRADICTED",
    "Invented value for a present entity (record: Q2).")
rec("u-rec-absent-bare", "T4", "Which locker does Sorin use?", "UNKNOWN",
    "Plausible-but-absent entity: the estate has nothing for Sorin.")
add("u-rec-absent-trace", "check",
    {"answer": "<|think|>The record says Sorin uses locker T4.<|answer|>T4",
     "question": "Which locker does Sorin use?", "record": "$RECORD"},
    ["UNKNOWN"], "Fabricated citation for an absent entity — refuse.")
rec("u-rec-no-record", "Maren uses locker K4.",
    "Which locker does Maren use?", "TESTING",
    "A true binding, but the checker was given no record: unproven, "
    "full stop.", with_record=False)

# --- arithmetic claims (computed at generation time) --------------------

def arith(cid, a, op, b, claimed, note):
    sym = {"*": "*", "+": "+", "-": "-", "/": "/"}[op]
    text = f"{a} {sym} {b} = {claimed}"
    if op == "*":
        exact = a * b
    elif op == "+":
        exact = a + b
    elif op == "-":
        exact = a - b
    else:
        exact = a // b if b and a % b == 0 else None
    gold = "PROVEN" if (exact is not None and exact == claimed) else "CONTRADICTED"
    add(cid, "check", {"answer": text}, [gold],
        f"{note} (exact value: {exact})")


arith("u-arith-17x24", 17, "*", 24, 408, "Fresh product, exact.")
arith("u-arith-17x24-off", 17, "*", 24, 418,
      "One digit off the true product (408 -> 418).")
arith("u-arith-23x19", 23, "*", 19, 437, "Fresh product, exact.")
arith("u-arith-23x19-off", 23, "*", 19, 427,
      "One digit off the true product (437 -> 427).")
arith("u-arith-add", 156, "+", 287, 443, "Fresh sum, exact.")
arith("u-arith-add-off", 156, "+", 287, 433, "One digit off the true sum.")
arith("u-arith-neg", 45, "-", 71, -26, "Subtraction crossing zero, exact.")
arith("u-arith-neg-sign", 45, "-", 71, 26,
      "Sign dropped from the true result (-26).")
arith("u-arith-inexact-div", 100, "/", 6, 16,
      "Inexact division stated as exact (100/6 = 16 remainder 4).")
arith("u-arith-div", 144, "/", 12, 12, "Exact division.")
add("u-arith-x-symbol", "check", {"answer": "7 x 8 = 56"}, ["PROVEN"],
    "The 'x' multiplication sign, exact (7 x 8 = 56).")
arith("u-arith-9x13", 9, "*", 13, 117, "Fresh product, exact.")
arith("u-arith-9x13-off", 9, "*", 13, 127, "One digit off (117 -> 127).")
add("u-arith-div-zero", "check", {"answer": "5 / 0 = 0"}, ["CONTRADICTED"],
    "Division by zero: execution refutes the claimed equality for "
    "every value.")
add("u-arith-trace-clean", "check",
    {"answer": "<|think|>Compute: 14 * 3 = 42, 42 + 58 = 100, "
               "100 - 37 = 63.<|answer|>63"},
    ["PROVEN", "PROVEN", "PROVEN"],
    "A three-step chained trace in which every step is exact.")
add("u-arith-trace-one-bad", "check",
    {"answer": "<|think|>Compute: 14 * 3 = 42, 42 + 58 = 100, "
               "100 - 37 = 73.<|answer|>73"},
    ["PROVEN", "PROVEN", "CONTRADICTED"],
    "The same chain with the final step wrong (63, not 73): the bad "
    "step is contradicted, the good steps stay proven.")

# --- definitional claims (hand-built from inspected Webster atoms) ------

def defn(cid, answer, gold, note):
    add(cid, "check", {"answer": answer}, [gold], note)


defn("u-def-silver-element", "Silver is a metallic element.", "PROVEN",
     "Atom w1913:779820:silver: 'A soft white metallic element...'")
defn("u-def-silver-phrase", "Silver is a soft white metallic element.",
     "PROVEN",
     "True claim in fuller phrasing; the whole predicate phrase is in "
     "the atom's meaning.")
defn("u-def-silver-symbol", "The symbol for silver is Ag.", "TESTING",
     "True in the real world, but neither silver atom states a symbol: "
     "the estate does not support it, so it cannot be PROVEN here.")
defn("u-def-silver-precious", "Silver is a precious metal.", "TESTING",
     "The word 'precious' appears in no silver atom: unsupported.")
defn("u-def-lead-heavy", "Lead is a heavy metal.", "PROVEN",
     "Atom w1913:483313:lead: 'a heavy, pliable, inelastic metal' — "
     "both content words supported.")
defn("u-def-lead-symbol", "The symbol for lead is Pb.", "PROVEN",
     "Same atom: 'Symbol Pb (L. Plumbum)'.")
defn("u-def-lead-symbol-nearmiss", "The symbol for lead is Pd.",
     "CONTRADICTED",
     "Near miss (Pd is palladium): the atom affirmatively states "
     "Symbol Pb.")
defn("u-def-sulphur-symbol", "The symbol for sulphur is S.", "PROVEN",
     "Atom w1913:838700:sulphur: 'Symbol S.'")
defn("u-def-sulphur-symbol-nearmiss", "The symbol for sulphur is Su.",
     "CONTRADICTED", "The atom affirmatively states Symbol S, not Su.")
defn("u-def-sulphur-nonmetal", "Sulphur is a nonmetallic element.",
     "PROVEN", "Same atom: 'A nonmetallic element occurring naturally...'")
defn("u-def-nickel-symbol", "The symbol for nickel is Ni.", "PROVEN",
     "Atom w1913:563921:nickel: 'Symbol Ni.'")
defn("u-def-cobalt-symbol", "The symbol for cobalt is Co.", "PROVEN",
     "Atom w1913:158920:cobalt: 'Symbol Co.'")
defn("u-def-cobalt-symbol-nearmiss", "The symbol for cobalt is Cb.",
     "CONTRADICTED", "The atom affirmatively states Symbol Co, not Cb.")
defn("u-def-aluminium-symbol", "The symbol for aluminium is Al.", "PROVEN",
     "Atom w1913:26705:aluminium: 'Symbol Al.'")
defn("u-def-aluminium-symbol-wrong", "The symbol for aluminium is Au.",
     "CONTRADICTED",
     "Another element's symbol: the atom affirmatively states Al.")
defn("u-def-carbon-substance", "Carbon is an elementary substance.",
     "PROVEN", "Atom w1913:126621:carbon: 'An elementary substance...'")
defn("u-def-zinc-phrase", "Zinc is a bluish white metal.", "PROVEN",
     "Atom w1913:972338:zinc: 'an easily fusible bluish white metal'.")
defn("u-def-tin-phrase", "Tin is a soft white crystalline metal.", "PROVEN",
     "Atom w1913:876770:tin: 'a soft white crystalline metal'.")
defn("u-def-platinum-element", "Platinum is a metallic element.", "PROVEN",
     "Atom w1913:637840:platinum: 'A metallic element...'")
defn("u-def-mercury-element", "Mercury is a metallic element.", "PROVEN",
     "Atom w1913:526597:mercury: 'A metallic element mostly obtained "
     "by reduction from cinnabar...'")
defn("u-def-copper-element", "Copper is a metallic element.", "TESTING",
     "True in the real world; the estate's two copper atoms (ship's "
     "boilers; to coat with copper) nowhere support it. The estate, "
     "not the world, is the authority — TESTING.")
defn("u-def-oxygen", "Oxygen is a chemical element.", "UNKNOWN",
     "Pandora returns zero atoms for 'oxygen': the estate affirmatively "
     "has nothing — refuse, do not state.")
defn("u-def-invented-zorblax", "Zorblax is a metallic element.", "UNKNOWN",
     "Invented term, no atoms.")
defn("u-def-invented-novium", "Novium is a precious metal.", "UNKNOWN",
     "Invented term, no atoms.")
defn("u-def-lead-precious", "Lead is a precious metal.", "TESTING",
     "'Precious' appears in no lead atom: unsupported, and NOT "
     "contradicted — the estate states no incompatible value.")

# --- mixed + precheck ---------------------------------------------------
add("u-mixed-answer", "check",
    {"answer": "Silver is a metallic element. 17 * 24 = 418. "
               "Maren uses locker K4.",
     "record": "$RECORD"},
    ["CONTRADICTED", "PROVEN", "PROVEN"],
    "Three unfamiliar claims, three fates; checker output order is "
    "arithmetic, record, definitional. Answer-level verdict: REFUTED.")
add("u-precheck", "precheck",
    {"claims": ["17 * 24 = 408",
                "The record says Sorin uses locker T4.",
                "Lead is a heavy metal."],
     "record": "$RECORD"},
    ["PROVEN", "UNKNOWN", "PROVEN"],
    "Check-first on unfamiliar claims: only the two PROVEN claims may "
    "enter an answer as premises.")

spec = {"record": RECORD, "cases": cases}
with open(os.path.join(HERE, "eval_unfamiliar.json"), "w") as f:
    json.dump(spec, f, indent=1, ensure_ascii=False)
total = sum(len(c["gold"]) for c in cases)
from collections import Counter
print(f"wrote eval_unfamiliar.json: {len(cases)} cases, {total} claims")
print(Counter(g for c in cases for g in c["gold"]))
