# Oasis Claim Graph — entity-level knowledge organisation (design)

*Status: **DESIGN ONLY — nothing here is built, and nothing in this
document changes the serving path.** Authority: Andrei's rulings of
2026-12-29 21:48 — Oasis stays **OFF the serving path**; no more
compute chasing ranking improvements; the next development direction
for Oasis is the **entity-level claim graph**. Organising principle,
Andrei's, verbatim in substance: **Oasis connects and reconciles
knowledge because the evidence supports those connections — not
because a fact happens to be popular.***

*Parent documents: `PANDORA-OASIS-CONCEPT.md` (the concept and its
doctrine), `CORDON-BLEED.md` (the marking vocabulary this design
stores), `EPISTEMIC-LANGUAGE-DESIGN.md` (scoped PROVEN and
invalidation, §§4–5, which this design applies to graph state).*

## 1. Why a claim graph, and why entities

Oasis v1 proved safe, unattended organisation — and did not prove
better retrieval. Its measured defect is named in the v1 record:
reconciliation claims were real assertions but **record-level
precision was ~0, because their subjects were headwords, not
entities**. A headword is a string in a dictionary; an entity is a
referent in the world that many sources can speak about. "Mercury"
the headword is one node; Mercury the element, Mercury the planet,
and Mercury the god are three entities that share a string and
almost nothing else. Organisation over headwords cannot reconcile,
because it cannot tell agreement from coincidence of spelling.

The claim graph is the structure that fixes the unit problem:
**entities** (referents) and **claims** (atomic assertions about
entities) as the units of state, connected by edges that exist only
where evidence supports them. It answers the concept document's
first open question — *what are Oasis's units of state: atoms,
claims, reconciliations, all three?* — as follows: **entities,
claims, and reconciliation records are the units of the graph;
atoms are not.** Atoms remain what they have always been: the
frozen evidence layer beneath, cited by claims, never edited,
never themselves organised.

## 2. Units and edges

### 2.1 Nodes

- **Entity node.** A referent resolved across the library: a
  substance, a person, a place, a work, an event, a symbol. Carries:
  a stable graph-local id; the names and headwords that attest it
  (each with its source); a type; and its disambiguation record —
  *why* these attestations are held to be one entity, stated as
  evidence (§3), never as a bare assertion. Entity identity is
  itself a claim and carries a mark (§4).
- **Claim node.** One atomic assertion about an entity —
  *(subject entity, attribute, value)* — in the same atomic shape
  Bleed decomposes answers into (`CORDON-BLEED.md` §3): "the symbol
  for lead is Pb", "gold is a metallic element". Carries: the
  assertion as stated; its provenance (source id, atom id, evidence
  version — the content hash of the evidence set it was drawn
  from); its era (a 1913 definition and a modern one are different
  evidence, and the graph says so); its Bleed mark and Four-States
  state (§4); and, for PROVEN claims, its scope triple and
  reproduction bundle id (§4).
- **Reconciliation record.** A first-class node, not an annotation:
  the record that two or more claims about the same entity and
  attribute disagree, what each side's evidence is, and — where a
  reconciliation is earned — which position the evidence supports
  and why. This is the citable object the concept document asked
  for: an answer can cite **the conflict itself**, not just one
  side of it (§5).

### 2.2 Edges

| Edge | Meaning | Admitted by |
|---|---|---|
| `ABOUT` | claim → the entity it asserts about | extraction, with the entity-resolution evidence recorded on the claim |
| `STATES` | source/atom → claim: *this source says this* | provenance at extraction — the atom's text, hash-pinned |
| `SUPPORTS` | evidence → claim: the evidence *checks out* for this claim | a Bleed check (reproduction) or AKI execution — never extraction alone |
| `CONTRADICTS` | claim ↔ claim: same entity, same attribute, incompatible values | both claims extracted with provenance; incompatibility shown, not vibes (§5) |
| `SAME_AS` | entity ↔ entity: two attestation clusters are one referent | the §3 evidence standard, at claim strength — a `SAME_AS` edge is a claim and is marked as one |
| `DERIVED_FROM` | claim → claim: this claim was derived from those premises | recorded at derivation; the premise rule governs what mark the derived claim may carry (§4) |
| `SUPERSEDES` | claim → claim, *via* a reconciliation record | only through a reconciliation record whose evidence is stated; never by edit, never by deletion |

Edges are **arrangement** — they live in the Oasis state layer,
exactly as the concept doctrine requires: motion in arrangement,
originals byte-identical beneath. Deleting or adding an edge
changes no source; the day an edge requires editing an atom, the
design has been violated, not extended.

## 3. What counts as evidence for a connection — and what never does

An edge is a claim about a relationship, and it is admitted under
the same discipline as any other claim in this programme.

**Evidence FOR a connection:**

- **Shared verified provenance.** Two claims trace to the same
  source, or to sources whose relationship is itself attested
  (a later edition of the same work, a stated abridgement). The
  provenance chain is hash-pinned end to end.
- **Definitional structure.** The library's definitional atoms
  state relationships in their own text — "X is a kind of Y",
  "the symbol for X is Y", cross-references a dictionary prints
  as part of the definition. A connection the source *states* is
  evidence; the graph is reading, not guessing.
- **Bleed-checkable claims.** Where a connection reduces to claims
  in Bleed's tractable classes (definitional, record, arithmetic),
  the connection can be *checked*, and its `SUPPORTS` edge earned
  by reproduction (`CORDON-BLEED.md` §5) rather than asserted.
- **Execution.** Quantitative relationships (quantities, dates as
  arithmetic, conversions) are checkable by AKI execution, the
  strongest evidence class the estate has.

**What NEVER counts:**

- **Popularity.** That a fact is widely repeated, in the library
  or in the world, is not evidence it is connected, correct, or
  central. Syndication is not corroboration: a hundred copies of
  one source are one source.
- **Query frequency and retrieval demand.** What is asked often
  is a fact about the askers, not about the knowledge. Demand
  signals are **demoted** (Andrei, 2026-12-29 21:48): the
  anonymised aggregate signals Oasis already collects (§6) may at
  most **order the verification queue** — which candidate edges
  get checked first — and may never constitute, weight, admit, or
  rank an edge. Ordering work is not evidence.
- **Co-occurrence alone.** Two entities appearing in the same
  atom, chunk, or answer is a *candidate generator*, nothing more:
  it may nominate an edge for checking, and the nomination is
  recorded as a nomination. An unchecked nomination is not an
  edge and appears nowhere in the graph as one.
- **Similarity alone.** String similarity, embedding proximity,
  or a model's sense that two things belong together may likewise
  nominate, never admit. This is the graph's form of the epistemic
  axiom: arrangement cannot manufacture evidence any more than a
  type can.

## 4. Marks and scope on the graph

The graph **stores** marks; it never mints them. Only a Bleed
check (by reproduction) or an AKI execution can raise a claim's
mark — the axiom of `EPISTEMIC-LANGUAGE-DESIGN.md` §2 applied to
Oasis: organisation propagates and demotes status; it does not
create it.

- Every claim node carries its **Bleed mark** — PROVEN, TESTING,
  CONTRADICTED, UNKNOWN, or DENIED — and its **Four-States state**
  (VERIFIED / UNVERIFIED / UNAVAILABLE / DENIED / CONTRADICTED,
  per `CORDON-BLEED.md` §4), with the evidence record that earned
  it: checker, verdict, source ids.
- A **PROVEN** claim node additionally carries its **scope
  triple** (Epistemic Design §4): *what exactly was verified* —
  the claim as stated, not a paraphrase; *against which evidence
  version* — the content hash of the evidence set the check
  consumed; *under which assumptions* — the named premises. And
  its **reproduction bundle id** (Bleed §5): a PROVEN whose bundle
  fails reproduction does not stand, in the graph exactly as in
  an answer.
- **Edges inherit honestly.** An edge is at most as strong as the
  weakest claim it connects, and a `SUPPORTS` edge is exactly as
  strong as the check that earned it. The **premise rule** runs
  along `DERIVED_FROM` paths: a claim derived from a TESTING
  premise is TESTING, however many graph paths converge on it —
  convergence of weak evidence is not a proof step, and the graph
  must not let topology launder status.
- **Invalidation propagates through the graph** (Epistemic Design
  §5). When a source is corrected, an atom's evidence version
  changes, or a proof is revoked, every claim node and edge bound
  to the old evidence version is **demoted to TESTING with an
  invalidation record** — never silently erased; "this was proven,
  against that evidence, and here is why it fell" is itself
  evidence, and the record is append-only. The graph is precisely
  the structure that makes the blast radius a **query** rather
  than an investigation: *what was bound to this evidence version?*
  is a traversal, and the design requires that traversal to exist
  before any PROVEN is stored in the graph at all. A demoted claim
  then has the two honest futures the epistemic design names:
  re-derive against the new evidence version, or stay demoted
  with its record.

## 5. Contradiction as a first-class edge

A `CONTRADICTS` edge is **stored, never resolved by deletion**.
Both claims remain in the graph with their marks, their
provenance, and their eras; the edge between them is knowledge —
the estate affirmatively knows these positions conflict — and is
handled under the same discipline as Bleed's CONTRADICTED mark:
a contradiction requires the estate to affirmatively state
incompatible values for the *same attribute of the same entity*.
Absence of support is not contradiction (Bleed's boundary guard:
unsupported stays TESTING), and disagreement across *different*
attributes is not contradiction either — it is two claims about
different things, and the graph that cannot tell the difference
will manufacture conflicts as readily as v1 manufactured
headword-subjects.

Reconciliation is a **record**, not an edit. A reconciliation
record (§2.1) states: the conflicting claims; each side's
evidence and provenance; the era relationship (a 1911
encyclopaedia against a modern text is a disagreement *across
time*, and the record weighs provenance and era openly rather
than silently preferring either); and, where the evidence earns
it, a `SUPERSEDES` relation with its reasoning. Where the
evidence does not earn a winner, the record says **contested**
and stops — holding a conflict honestly is a result, and forcing
one is how a library becomes a rumour with good filing. The
Four-States Doctrine is the record's vocabulary throughout: what
is agreed, what is contested, what is unknown, and on what
evidence — the concept document's "reconciliation of thoughts",
made checkable.

## 6. Privacy boundaries (as already implemented — the design inherits, it does not renegotiate)

- The graph is built **from the frozen library only**. No node,
  edge, or attribute in it has a private interaction as its
  provenance.
- **Anonymised signals only** (Andrei, 2026-12-29 20:32):
  aggregate retrieval counts across sessions; **no user or
  session identifiers retained**; rare queries **suppressed below
  the aggregation threshold of 25 events**, so a rare private
  query can never influence shared state. Even within those
  bounds, §3 caps what signals may do: order verification work,
  nothing else.
- **Private conversation content is never absorbed.** Pandora is
  shared; Nodus is private; they never merge — no claim enters
  this graph from a Cordon or Moliboo conversation, at any mark,
  ever. (This is also why the affect layer's Nodus tags,
  `CORDON-AFFECT.md` §3.4, can never become graph input.)
- **Separate from training.** Graph construction and the
  scheduled Oasis motion cycles are organisation only. Cycles
  never trigger or feed training, and training never consumes
  graph state as an input under this design.

## 7. Staged build plan — offline first, measurable at every stage

Every stage is **offline and read-only against the originals**
(hashes verified before and after), runs inside
`modula-agent-run`, and touches no serving path. A stage's
measures are its exit criteria; a stage that misses them stops
the programme at that stage, with the record published — the
Fraction Plan's discipline, applied to knowledge.

- **Stage 0 — Entity inventory.** Resolve attestations in the
  frozen library into candidate entities, with the §3 evidence
  recorded per resolution. *Measures:* entities per headword on
  the polysemous headwords (the Mercury problem, counted);
  entity-resolution precision on a hand-labelled sample, labelled
  before the resolver runs. Exit: precision high enough that
  Stage 1's claims would be about entities, not strings — the
  exact bar set from the sample, in the stage's plan, before it
  runs.
- **Stage 1 — Claim extraction, tractable classes only.**
  Definitional claims first (the library's core atoms are
  definitional by construction), then record and arithmetic
  where the sources support them. Every extracted claim is
  Bleed-checked at extraction and stored with its mark, scope,
  and bundle. *Measures:* extraction precision on a labelled
  sample; **false-PROVEN = 0**, the standing Bleed requirement,
  counted separately as always.
- **Stage 2 — Evidence edges and contradiction detection.**
  `STATES` from provenance, `SUPPORTS` from checks,
  `CONTRADICTS` within (entity, attribute) pairs. *Measures:*
  contradiction precision and recall on a labelled conflict set,
  against v1's record-level precision of ~0 as the baseline this
  stage exists to beat. A stage that cannot beat ~0 has not
  fixed the unit problem and does not proceed.
- **Stage 3 — Reconciliation records and the invalidation
  drill.** Reconciliation records over Stage 2's conflicts; then
  the drill: correct one atom *in a working copy* (originals are
  never the test fixture), and verify the blast-radius query
  returns exactly the dependent claim and edge set, each demoted
  with its invalidation record, nothing else touched.
  *Measures:* blast-radius precision/recall against the
  hand-computed dependent set; zero silent erasures.
- **Stage 4 — Offline evaluation, and only then a proposal.**
  With the graph as an *offline* retrieval and reconciliation
  aid, re-run the frozen Pandora probe sets (answerable and
  abstention) and compare against the static index, on the
  record. Only a measured win here earns a **proposal to Andrei**
  about the serving path. This design does not pre-authorise
  one, and a Stage 4 that ties or loses is a publishable result,
  not a failure to be argued around.

## 8. What this design is not, and what remains open

- It is **not a ranking system**. Nothing in the graph orders
  answers by popularity, demand, or salience; the v1 salience
  mechanisms stay retired unless evidence — not enthusiasm —
  revives them.
- It is **not a serving change**, a training input, or a
  schedule. The staged plan is a design for work that still
  needs its own go, stage by stage.
- **Open:** entity resolution across eras and languages
  (transliterated names, renamed places, reclassified species)
  is the hardest unsolved piece and Stage 0's real subject;
  claim extraction beyond Bleed's tractable classes is research,
  not a stage; the graph's storage form (files beside the Oasis
  state vs a Pandora-side store) is undecided and is a Stage 0
  input, not an assumption; and the domain packs of the concept
  document, when they come, are views over this graph under the
  same evidence rules — designed later, on this foundation, not
  improvised beside it.
