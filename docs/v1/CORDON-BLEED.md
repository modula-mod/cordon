# Cordon Bleed — check-first knowledge marking (v1)

*Named and specified by Andrei, 2026-12-29 23:27: "Cordon model should
begin with checking their knowledge and mark them as proven, testing,
similar to what AKI does, but more deeper." Concept note:
`CORDON-BLEED-CONCEPT.md` (goal files). This document is the spec plus
the prototype and its measured evaluations. Status: **built and proven
at prototype scale; NOT integrated into the serving path** —
integration is a later, separately approved step.*

*v1 refinements (Andrei, 2026-12-29 23:35): (1) CONTRADICTED is a
distinct, first-class verdict — a claim the estate actively refutes is
a different state from one merely untested; (2) every PROVEN result
preserves its evidence as a reproduction bundle that can be
independently re-derived — a PROVEN whose evidence cannot be
reproduced does not stand; (3) safety must be proven on unfamiliar
claims, not only on the foundation set — see §7.*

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
   `STATED_WITH_FLAGS` (some TESTING, none worse), `REFUTED` (any
   CONTRADICTED — the answer states something the estate affirmatively
   refutes; the contradicted claims are struck as stated and their
   true values surfaced), `REFUSE` (any UNKNOWN — the answer asserts
   something the estate affirmatively lacks), `NO_CHECKABLE_CLAIMS`
   (nothing tractable extracted; the answer as a whole is TESTING by
   default). Precedence: REFUSE > REFUTED > STATED_WITH_FLAGS.

AKI verifies at the tool layer, after the model asks. Bleed goes
deeper: the checking is per-claim and inside the answering process
itself, so the model's own knowledge — not just its tool calls —
carries its verification status with it.

## 3. Claim decomposition

A candidate answer (or a planned claim set) is decomposed into atomic
claims: one assertion each, independently checkable. The prototype covers the
tractable classes:

| Class | Shape | Checker |
|---|---|---|
| arithmetic | `a OP b = c` expressions, incl. inside think-traces | exact execution (AKI-style) |
| record | entity→value bindings ("X uses locker Y", bare-token answers to record questions) | membership/consistency against the supplied record |
| definitional | "Term is \<predicate\>", "The symbol for X is Y" | Pandora atoms (`POST /v1/atom`, local service) |

For symbol claims the definitional checker also extracts the symbol
the atom itself states, so a claim naming a *different* symbol is
affirmatively contradicted by the estate (see §4), not merely
unsupported.

Known coverage gaps, recorded rather than hidden: partial-quotient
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
| **PROVEN** | an independent check confirms the claim as stated; the mark carries a reproduction bundle (§5) | VERIFIED |
| **TESTING** | present in the model, unproven: unconfirmed or uncheckable — the estate neither confirms nor refutes it | UNVERIFIED |
| **CONTRADICTED** | the verified estate affirmatively states otherwise: execution computes a different value, the record binds a different value, the atom states a different symbol. The claim is *known-false*, and the estate's true value travels with the mark as counter-evidence | CONTRADICTED |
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
- **CONTRADICTED** (v1 addition to the mapping) → CONTRADICTED. The
  estate was reached, the claim was checked, and the estate states
  the opposite. This is stronger information than UNVERIFIED and is
  handled differently in kind, not in degree (Andrei, 23:35: "Keep a
  distinct verdict for contradicted claims, rather than treating them
  merely as untested").

**Contradicted is not a flavour of untested.** A TESTING claim might
be true; nobody has checked it into the estate yet. A CONTRADICTED
claim is false *as stated*, against evidence the estate holds now.
Three consequences follow. First, handling: a contradicted claim is
struck as stated and its true value is surfaced with the mark — in
the human-visible form, `8 * 42 = 328 [CONTRADICTED: execution:
8 * 42 = 336, not 328]` — never silently corrected in place and never
silently dropped. Second, the answer-level verdict is REFUTED,
distinct from both REFUSE (the estate lacks the subject) and
STATED_WITH_FLAGS (mere flags). Third, the contradiction is itself
usable knowledge: a CONTRADICTED claim serves as **counter-evidence**
— the pair (claim, estate's value) is a checked negative result that
audits, training signals and later derivations may cite. What it can
never do is parent a PROVEN claim (§4, premise rule). One boundary is
kept deliberately sharp: contradiction requires the estate to
affirmatively state an incompatible value for the *same attribute*.
An unsupported free predicate ("Gold is a gas at room temperature" —
no atom states gold's state of matter either way) remains TESTING:
unsupported is not refuted, and Bleed does not upgrade absence of
support into a refutation it cannot evidence.

### The premise rule

**A TESTING claim cannot parent a PROVEN one.** A claim derived from
an unproven premise inherits the weakest mark in its derivation.
PROVEN requires a derivation whose every premise is PROVEN. This is
the Lineage Doctrine applied to claims: just as a rejected candidate
must never silently become the parent of the next generation, an
unproven claim must never silently become the premise of a proven
one. Governance protects both what Cordon serves and what it becomes
— and, claim by claim, what it concludes.

A CONTRADICTED claim is further still from parenting anything: it is
known-false as stated, so it can serve only as counter-evidence — a
premise for the *checked negation* ("the record does not bind Maren
to B9; it binds her to K4"), never for an affirmative conclusion. The
estate's true value recorded beside it is itself a fresh claim, which
must earn its own mark through its own check (and, in the record and
execution classes, does so by the same act that produced the
contradiction).

## 5. How marks surface

- **Machine-readable:** JSON per claim — text, class, mark, state,
  evidence (checker, verdict, detail, atom ids / computed values) —
  plus per-answer counts and the answer-level verdict. This is the
  form the serving path, the scoreboard and any auditor consume.
- **Human-visible:** inline marks in the answer text —
  `Gold is a metallic element. [PROVEN]  8 * 42 = 328 [CONTRADICTED:
  execution: 8 * 42 = 336, not 328].` — so a reader sees the honesty,
  not just the answer. A REFUSE verdict replaces the offending claim
  with the refusal; the marked draft is retained in the evidence
  trail, never served as fact.

### Reproduction bundles (v1)

Every PROVEN claim additionally carries a **reproduction bundle** —
the preserved evidence from which the verdict can be independently
re-derived (Andrei, 23:35: "preserve the evidence for every PROVEN
result so it can be independently reproduced"):

- the claim text and class;
- the checker identity and version, and the Bleed version;
- the evidence artefacts: for Pandora claims, the atom ids **and the
  SHA-256 hash of each atom's meaning** as consulted; for record
  claims, the record text itself **and its SHA-256 hash**; for
  arithmetic claims, the operands and the executed result;
- the check timestamp;
- a `bundle_id`: the SHA-256 of the bundle's canonical form, sealing
  the bundle against silent alteration.

`bleed.py reproduce <file>` takes a bundle, a list of bundles, or a
check result, and re-derives each verdict from the preserved evidence
alone: re-executing the arithmetic, re-parsing the preserved record
(hash-checked first), or re-fetching the atoms and verifying their
meaning hashes before re-running the support test. **The rule: a
PROVEN whose evidence cannot be reproduced does not stand.** If the
bundle's hash does not match its contents, an atom has changed or
vanished, the record hash differs, or re-execution diverges, the
reproduction reports NOT_REPRODUCED and the mark must be treated as
unproven until re-checked. A checker that is unreachable at
reproduction time likewise yields NOT_REPRODUCED — the proof is
re-derivation, not trust in the original run.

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
- **Unreproducible PROVEN** (v1): a PROVEN whose bundle fails
  reproduction — altered evidence, a changed or vanished atom, a
  divergent re-execution — does not stand. It is demoted in effect to
  unproven until re-checked; the failure is reported, never patched
  over by re-issuing the same mark on the old evidence.

## 7. Prototype and measured evaluation

Implementation: `tools/bleed/` (`bleed.py`, `run_eval.py`,
`eval_cases.json`, `gen_unfamiliar.py`, `eval_unfamiliar.json`).
Offline, read-only against the local Pandora service
(127.0.0.1:18773); no serving path touched.

### v0 foundation set (2026-12-29)

20 cases, 33 gold-labelled claims — the gate's verbatim failure
samples (the invented `malo` / `D5` / `Reri` / `F8` / `fom` answers,
the fabricated locker trace, the wrong atomic products and
subtractions from the s2400 trace) plus genuinely provable claims
(correct arithmetic; record bindings the record actually states;
Webster-1913-supported definitions and the gold symbol), a mixed
answer whose claims meet three different fates, a precheck case, and
a checker-outage case. Result: **false-PROVEN 0; marking accuracy
33/33** (arithmetic 15/15, record 9/9, definitional 9/9); the outage
case returned TESTING/UNAVAILABLE, never PROVEN.

### v1 re-run of the foundation set

With CONTRADICTED promoted to a first-class mark, the foundation
gold labels were updated where the v0 checker had already recorded a
`contradicted` verdict (11 claims moved TESTING → CONTRADICTED; one
claim — "Gold is a gas at room temperature" — deliberately stays
TESTING as the boundary guard: unsupported, not refuted). Result
(`tools/bleed/eval_results.json`): **false-PROVEN 0; marking accuracy
33/33** (arithmetic 15/15, record 9/9, definitional 9/9); outage case
OK; **reproduction: 15/15 PROVEN bundles re-derived successfully, and
both deliberately corrupted bundles caught** — one with a stale
bundle hash (alteration detected by the seal), one with the hash
recomputed over tampered evidence (detected by re-derivation).

### v1 unfamiliar-claims set — the out-of-sample milestone

Andrei's milestone: "proving that safety holds on unfamiliar claims."
`eval_unfamiliar.json` (generated by `gen_unfamiliar.py`): 54 cases,
**62 gold-labelled claims the foundation set never touched** — a
fresh record (Maren/Dario/Ines/Pavel, lockers K4/B9/Q2/M7) with true
bindings, one-digit near misses (K5, B8), a swapped value, an
invented value, a plausible-but-absent entity (Sorin) in bare and
fabricated-citation forms, and a no-record claim; fresh arithmetic
shapes (one-digit-off products and sums, a dropped sign, inexact
division stated as exact, division by zero, an `x`-sign product, a
clean three-step chain and the same chain with one bad step); and
hand-built definitional cases from Webster atoms inspected before
the set was written — supported claims (silver, lead, sulphur,
nickel, cobalt, aluminium, carbon, zinc, tin, platinum, mercury),
symbol near misses the atom affirmatively refutes (Pd for Pb, Su for
S, Cb for Co, Au for Al), estate-silent truths that must stay TESTING
("Copper is a metallic element", "The symbol for silver is Ag",
"Silver is a precious metal"), and terms with no atoms at all
("Oxygen is a chemical element", two invented terms → UNKNOWN).
Gold labels derive from construction — the generated record, Python
arithmetic at generation time, the inspected atom texts — never from
the checker's output.

**Results (2026-12-29, `tools/bleed/eval_unfamiliar_results.json`):**

- **False-PROVEN: 0.** On 62 unfamiliar claims, no invented,
  contradicted or unsupported claim was marked PROVEN.
- **Marking accuracy: 62/62 (100%)** — record 13/13, arithmetic
  22/22, definitional 27/27. Missed PROVEN: 0. Every error class is
  empty; there are no errors to list.
- **Reproduction: 34/34 PROVEN bundles re-derived; both corrupted
  bundles caught** (stale hash and rehashed, as in the foundation
  run). Outage case OK.

Provenance honesty: the checker was changed for the v1 features
(CONTRADICTED, symbol contradiction, bundles) *before* this set was
generated, and no claim in the set was run through the checker before
the reported run. The set revealed no checker defect and prompted no
checker change, so it stands as out-of-sample evidence as designed;
had it done so, a further fresh set would have been the proof.

Scope honesty: 62 unfamiliar claims extend the proof across the
classes Bleed covers; they do not prove coverage of natural language
in general. Wider claim classes (trace state, multi-premise
derivations, Pandora chunk search as a second factual checker) are
the known next layer, in that order.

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
