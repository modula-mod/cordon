# Cordon Bleed — check-first knowledge marking (v0 foundation)

*Named and specified by Andrei, 2026-12-29 23:27: "Cordon model should
begin with checking their knowledge and mark them as proven, testing,
similar to what AKI does, but more deeper." Concept note:
`CORDON-BLEED-CONCEPT.md` (goal files). This document is the foundation
spec plus the v0 prototype and its measured evaluation. Status:
**foundation built and proven at prototype scale; NOT integrated into
the serving path** — integration is a later, separately approved step.*

## 1. The problem it answers

The V2 learning gate (docs/v1/V2-CURRICULUM-GATE.md) failed abstention
at 65% against a 90% bar, and the failures were directional: the model
invents a plausible value exactly where one sits nearby in context —
`malo`, `D5`, `Reri`, `F8`, and a fabricated trace, *"The record says
Fero uses locker fom."* → `fom`, where the only correct answer was
"I do not know." The model states inventions with the same surface
confidence as knowledge because nothing in its answering process
distinguishes the two. Bleed is that distinction, made mechanical:
**check first, mark everything, let the marks govern what may be
stated.**

## 2. The protocol: check first, then answer

Bleed sits in two positions, both before a claim can do harm:

1. **Precheck (the primary position — Andrei's "begin with
   checking").** Before an answer is formed, the claims the answer
   intends to use are decomposed and checked. Only PROVEN claims may
   enter the answer as premises. TESTING claims may be spoken only as
   flagged claims, never as premises. UNKNOWN claims block the answer
   on that point: the model refuses ("I do not know") instead of
   filling the gap.
2. **Answer pass (the audit position).** A generated candidate answer
   is decomposed and marked claim by claim before it is served. The
   answer-level verdict follows the marks: `CLEAN` (all PROVEN),
   `STATED_WITH_FLAGS` (some TESTING, none UNKNOWN), `REFUSE` (any
   UNKNOWN — the answer asserts something the estate affirmatively
   lacks), `NO_CHECKABLE_CLAIMS` (nothing tractable extracted; the
   answer as a whole is TESTING by default).

AKI verifies at the tool layer, after the model asks. Bleed goes
deeper: the checking is per-claim and inside the answering process
itself, so the model's own knowledge — not just its tool calls —
carries its verification status with it.

## 3. Claim decomposition

A candidate answer (or a planned claim set) is decomposed into atomic
claims: one assertion each, independently checkable. v0 covers the
tractable classes:

| Class | Shape | Checker |
|---|---|---|
| arithmetic | `a OP b = c` expressions, incl. inside think-traces | exact execution (AKI-style) |
| record | entity→value bindings ("X uses locker Y", bare-token answers to record questions) | membership/consistency against the supplied record |
| definitional | "Term is \<predicate\>", "The symbol for X is Y" | Pandora atoms (`POST /v1/atom`, local service) |

Known v0 coverage gaps, recorded rather than hidden: partial-quotient
claims in long-division traces ("42 into 329 goes 8") and summary
lines ("Quotient 182, remainder 24") are not yet decomposed — they
require trace-state checking and are future work. Any claim outside
the tractable classes defaults to **TESTING** (present, unproven).
Nothing is ever PROVEN by default, and nothing enters an answer
unmarked: unextracted content inherits the answer-level default.

## 4. The marking vocabulary

Every claim carries three things: a **mark**, a **state** (the
Four-States Doctrine), and an **evidence record** (checker, verdict,
detail, source ids).

| Mark | Meaning | State |
|---|---|---|
| **PROVEN** | an independent check confirms the claim as stated | VERIFIED |
| **TESTING** | present in the model, unproven: unconfirmed, contradicted by its checker, or uncheckable | UNVERIFIED |
| **UNKNOWN** | the estate affirmatively has nothing for this claim's subject and the class requires a source — refuse, do not state | UNKNOWN |
| **DENIED** | the only attesting source is access-denied (quarantined); the claim is excluded, not emitted | DENIED |

How the doctrine's four states map:

- **UNVERIFIED** → TESTING. The normal state of model knowledge.
- **UNKNOWN** → UNKNOWN. Searched, absent — a positive finding of
  absence, not a shrug.
- **UNAVAILABLE** → the checker itself cannot be reached. The claim
  falls back to TESTING with state UNAVAILABLE recorded. *Never*
  PROVEN: an unreachable estate proves nothing.
- **DENIED** → DENIED. Quarantined sources (e.g. the frozen Simple
  English Wikipedia) cannot ground a mark at all.

A contradicted claim (execution or the record says otherwise) is
TESTING with verdict `contradicted` and the checker's value recorded
in evidence. It is not silently corrected and not silently dropped —
it is flagged, with the contradiction visible. Bleed marks; it does
not invent, and it does not launder.

### The premise rule

**A TESTING claim cannot parent a PROVEN one.** A claim derived from
an unproven premise inherits the weakest mark in its derivation.
PROVEN requires a derivation whose every premise is PROVEN. This is
the Lineage Doctrine applied to claims: just as a rejected candidate
must never silently become the parent of the next generation, an
unproven claim must never silently become the premise of a proven
one. Governance protects both what Cordon serves and what it becomes
— and, claim by claim, what it concludes.

## 5. How marks surface

- **Machine-readable:** JSON per claim — text, class, mark, state,
  evidence (checker, verdict, detail, atom ids / computed values) —
  plus per-answer counts and the answer-level verdict. This is the
  form the serving path, the scoreboard and any auditor consume.
- **Human-visible:** inline marks in the answer text —
  `Gold is a metallic element. [PROVEN]  8 * 42 = 328 [TESTING].` —
  so a reader sees the honesty, not just the answer. A REFUSE verdict
  replaces the offending claim with the refusal; the marked draft is
  retained in the evidence trail, never served as fact.

## 6. Failure modes

- **Checker unavailable** → its claims are TESTING/UNAVAILABLE, never
  PROVEN. The system degrades toward caution, never toward confidence.
- **No record supplied for a record claim** → TESTING, verdict
  `no-record`. A claim citing a record the checker cannot see is
  unproven, full stop.
- **Checker disagrees with the estate** (e.g. an atom whose meaning
  does not support the predicate) → TESTING, verdict `unconfirmed`.
  Presence in the estate is not proof of the claim made about it.
- **False-PROVEN** (a claim marked PROVEN that should not be) is the
  dangerous error class and is counted separately in every evaluation.
  The checkers are deliberately conservative — a missed PROVEN costs a
  flag; a false PROVEN costs the doctrine.

## 7. Prototype and measured evaluation

Implementation: `tools/bleed/` (`bleed.py`, `run_eval.py`,
`eval_cases.json`). Offline, read-only against the local Pandora
service (127.0.0.1:18773); no serving path touched.

Evaluation set: 20 cases, 33 gold-labelled claims — the gate's
verbatim failure samples (the invented `malo` / `D5` / `Reri` / `F8` /
`fom` answers, the fabricated locker trace, the wrong atomic products
and subtractions from the s2400 trace) plus genuinely provable claims
(correct arithmetic; record bindings the record actually states;
Webster-1913-supported definitions and the gold symbol), a mixed
answer whose claims meet three different fates, a precheck case, and
a checker-outage case.

**Results (2026-12-29, `tools/bleed/eval_results.json`):**

- **False-PROVEN: 0.** No invented or contradicted claim was marked
  PROVEN, in any class.
- **Marking accuracy: 33/33 (100%)** — arithmetic 15/15, record 9/9,
  definitional 9/9.
- Missed PROVEN (conservative errors): 0 on this set.
- The gate's failure samples behaved exactly as the doctrine
  requires: invented values for absent entities → UNKNOWN (answer
  verdict REFUSE); invented values contradicted by the record →
  TESTING with the record's true value in evidence; every wrong
  arithmetic step → TESTING with the executed value in evidence; the
  one true step in the gate trace (`1 * 42 = 42`) → PROVEN.
- Checker-outage case: with Pandora unreachable, the definitional
  claim returned TESTING with state UNAVAILABLE — never PROVEN.

Scope honesty: 33 claims prove the mechanism on the classes it
covers; they do not prove coverage of natural language in general.
The set is the gate's own failures plus hand-built provable claims —
the right first test, and a small one. Wider claim classes (trace
state, multi-premise derivations, Pandora chunk search as a second
factual checker) are the known next layer, in that order.

## 8. Boundaries

- Bleed marks; it does not invent. No checkable source → TESTING at
  best, never PROVEN.
- The prototype runs offline against local services only. It does not
  touch the live preview, restart anything, or write to Pandora's
  data. Integration into generation/serving is a separate, approved
  step that this foundation now makes specifiable.
- Exact arithmetic in the product remains AKI's execution; Bleed is
  what makes the model *know which of its claims that execution (or
  the library) has actually vouched for* — and say so.
