# The Epistemic Language — design track (Phase 3)

*Cordon Language programme, Phase 3 — the north star, added
2026-12-30 on Andrei's authorisation ("So then do it") of the
design statement below. Companion to `docs/v1/PURITY-AUDIT.md`
(Phase 1) and `docs/v1/LANGUAGE-PROGRAMME.md` (Phase 2). Phases
1–2 land first; this track designs what they are ultimately
*for*.*

## The five principles (the design statement, in substance)

1. **Epistemology is native, not an add-on.** A claim carries
   its status in its bones — values know whether they are
   PROVEN, TESTING, or UNKNOWN — and the compiler refuses to
   let an unproven thing silently hold up a proven one. A PROVEN
   result cannot be constructed from TESTING/UNKNOWN inputs
   without an explicit, visible act: a proof step, an
   AKI-style execution check, or a deliberate demotion of the
   result.
2. **The programme is its own evidence.** Deterministic,
   reproducible, hash-pinned builds as language guarantees.
   "It worked on my machine" should be ungrammatical: if it
   cannot be re-derived, it cannot be claimed.
3. **Small core.** Frozen, provable, holdable in one mind. The
   core's minimalism is a stated design constraint with a
   budget; growth happens outside the core by demonstrated
   need, each addition earning its place like a lineage
   advancement.
4. **Two kinds of authors.** Humans and models read the same
   text with the same meaning. Surface decisions are evaluated
   for machine-parseability and human legibility together;
   ambiguity a human resolves by vibe and a model resolves by
   guessing is a defect in the language, not in the reader.
5. **Growth by proof.** Bootstrap in itself; the
   stage2==stage3 fixpoint as the standing proof; rejected
   designs to quarantine. The language advances only on
   demonstrated improvement, like the model lineage.

## The Axiom (Andrei, 2026-12-30 00:06) — foundational

> "I particularly like epistemic types as a language-level
> feature. Imagine Cordon rejecting a program at compile time
> because it tries to use an unverified claim where verified
> evidence is required. The crucial distinction is that a type
> can enforce how evidence is used, but it cannot magically
> establish that the evidence is true. AKI and reproducible
> verification still have to earn that status."

This axiom governs everything below it, and where the first
draft of this design conflicted with it, the axiom wins (see
§3, where the draft's `assert_proven` does not survive it).
Its consequences, stated as design law:

1. **The type system is an evidence-*use* discipline only.**
   It propagates status, requires status, and demotes status.
   It never *creates* PROVEN. The checker is a border guard,
   not a mint.
2. **PROVEN has introduction forms, and only three kinds:**
   a verified proof step — AKI-style execution; an estate
   check whose reproduction bundle re-derives (Bleed); a
   sealed-artefact check (Seal). The compiler treats these
   the way other languages treat `unsafe` blocks: few,
   syntactically visible, counted in build output, listed in
   the artefact's provenance. A programme's entire PROVEN
   surface can be audited by listing its introduction sites.
   Everywhere else, the grade can only stay level or fall.
3. **An author's word is not an introduction form.** No
   annotation, assertion, comment, or declaration by the
   author of a programme can make a value PROVEN. What an
   author *can* do is **attest**: attach their name to a
   claim, producing TESTING-with-provenance — a value whose
   record says *who* stands behind it and that no machine
   check does. Attestation is accountability, not evidence.

## The Scope Principle (Andrei, 2026-12-30 00:07) — binding

> "I'd also bind a PROVEN value to its scope: exactly what
> was verified, against which evidence version, under which
> assumptions. A changed premise or revoked proof must
> invalidate it. There's precedent in proof-carrying code
> and refinement types; Cordon's distinctive opportunity is
> bringing those principles into an AI-native language and
> its knowledge lifecycle."

PROVEN is therefore never a bare grade: it is a grade
*bound to a scope* — the triple (what exactly was verified ·
against which evidence version · under which assumptions).
§4 works out the mechanics: scope as part of the type,
composition across scopes, invalidation semantics, and the
propagation path from the living evidence estate (Pandora /
Oasis) through Bleed and Seal into programmes and models.
The precedent is acknowledged in §4.5 — proof-carrying code
and refinement types are the ancestors; what Cordon adds is
authorship by models, evidence that *changes*, and
revocation that propagates.

## 1. Where Cordon actually stands (the ground this is built on)

- **Types today are names.** The checker's type representation
  is a string (`fn_ret: string` in `check_fn`), matched by name
  with a numeric-widening family (i64↔f64) "when inferable".
  There is no effect system, no generics, no traits — the spec
  lists them as unimplemented (docs/LANGUAGE.md). Grades
  therefore extend an existing, simple representation; they do
  not fight a sophisticated one.
- **Parameterised types exist as precedent.** `Tensor<f32,
  [batch, sequence, hidden]>` already parses type arguments;
  tensor values are i64 handles into runtime state — the
  language already accepts "a scalar that stands for something
  with structure behind it", which is exactly what an
  evidence-carrying value is.
- **The vocabulary already exists and is proven.**
  `docs/v1/CORDON-BLEED.md` standardised PROVEN / TESTING /
  CONTRADICTED / UNKNOWN / DENIED, the Four-States mapping,
  reproduction bundles (`bundle_id` = SHA-256 of the canonical
  bundle), and the premise rule: *a TESTING claim cannot parent
  a PROVEN one; a derived claim inherits the weakest mark in
  its derivation.* Phase 3 does not invent an epistemology; it
  promotes Bleed's from a tool protocol into the type system.
- **The honesty wart to name first.** The current checker
  documents that `to_i64` / `to_f64` return `0` / `0.0` when a
  string is not a number, and callers "must validate the input
  themselves". That is precisely a silent promotion — a failed
  parse wearing the costume of a value — and the epistemic
  design exists to make that class of thing unrepresentable
  rather than merely discouraged.

## 2. The core mechanism: grades on types

**A grade is a qualifier on a type, not a new type.** Every
type `T` carries a grade from the lattice

```
proven  ⊐  testing  ⊐  unknown
```

Derivation joins grades by **weakest link** (the premise rule,
mechanised): the grade of any expression is the minimum grade
of its inputs, unless a proof step (§3) raises it. Two Bleed
marks are deliberately **not** grades:

- **CONTRADICTED is an outcome, not a grade.** A contradicted
  value is known-false as stated; it may not be *held* as a
  value at all. Checks therefore return a sum: either the
  value (at the earned grade) or a `Refuted` object — the
  (claim, estate's-true-value) pair — whose type lets it flow
  only into counter-evidence positions (audits, negations,
  training signals), never into value positions. The type
  system enforces what Bleed's spec states in prose.
- **DENIED is a provenance exclusion, not a grade.** Values
  whose only source is a denied (quarantined) source cannot be
  constructed; this is enforced at the source boundary (the
  checker rejects the import/read), not tracked per value.

And PROVEN, per the Scope Principle, is **never a bare
grade**: it is always `proven<S>` for a scope S (§4) — what
was verified, against which evidence version, under which
assumptions. §2 presents the lattice; §4 binds it.

**Syntax** (in the language's existing style — explicit tokens,
no context-sensitive grammar, per principle 4):

```cordon
let rate: proven f64 = prove quote.fee by execution;
var note: testing string = draft;              // the default world
let total: proven f64 = rate * 2.0;            // proven * proven-literal
let guess: testing f64 = rate * draft_amount;  // weakest link: testing
```

- Grades are written as a prefix qualifier in type position.
- **Unmarked means TESTING.** This is Bleed's "nothing is
  PROVEN by default" made the language default, and it is what
  makes interop survivable (§7): all existing code is valid,
  and all of it is honestly labelled.
- Function signatures declare the grades they require and
  return: `fn fee(x: proven f64) -> proven f64`. Passing a
  TESTING argument where PROVEN is required is a checker
  error, in the existing diagnostic style:
  `error: f:12:4: testing value used as proven premise; insert
  a proof step, or demote the result`.
- **Grade transparency by default.** A function that does not
  declare grade requirements is grade-polymorphic in the only
  way v1 allows: its result grade is the minimum of its
  argument grades. Libraries therefore work at every grade
  without being rewritten per grade — the mechanism that keeps
  the marking burden (the design's biggest ergonomic risk,
  §8) from becoming a tax on every call.

**Demotion is free and silent-safe; promotion is never
implicit.** Using a PROVEN value where TESTING is expected
needs no ceremony (weakening cannot manufacture truth).
Raising a grade happens only through §3.

## 3. Introduction forms — the only doors upward

Per the Axiom, PROVEN enters a programme at exactly three
kinds of boundary — the introduction forms — each a verified
proof step in which a checker independent of the author runs
and evidence is produced:

1. **`prove e by execution`** — AKI-style execution check.
   The expression (or the claim it encodes) is executed by a
   named, versioned checker; on success the value is PROVEN
   and an `Evidence` value (the reproduction bundle: claim,
   checker identity/version, evidence artefacts with hashes,
   timestamp, `bundle_id`) is produced alongside it. On
   contradiction the step yields `Refuted`, not a value.
2. **`prove e by check(source)`** — estate check, Bleed-style:
   the claim is checked against a named verified source
   (Pandora atom set, a sealed record). Same outcomes as (1).
   If the source is unreachable the result stays TESTING with
   state UNAVAILABLE — an unreachable estate proves nothing,
   in the type system exactly as in Bleed.
3. **Compile-time evaluation of the constant fragment** —
   an execution introduction form, not a separate kind of
   magic: the compiler *executes* arithmetic and logic over
   literals and PROVEN constants (and the evaluator is itself
   inside the fixpoint's coverage, so its executions are
   reproducible by construction). `8 * 42` in a proven
   context is PROVEN because it was executed, not because it
   was declared — and `8 * 42 = 328` as a *claim* is refutable
   at compile time. Deliberately narrow: the constant
   fragment only; anything the compiler did not execute, it
   does not promote.

**Attestation — what an author may do instead of asserting:
`attest(e, by: name)`.** *Design correction, recorded: the
first draft of this section offered `assert_proven(e)`, an
explicit act by which an author could raise a value to
PROVEN, audited after the fact. The Axiom (00:06) abolishes
it: an author's act, however visible, is author-claimed
provenance, and author-claimed provenance is TESTING with
the author's name on it.* `attest` therefore produces a
TESTING value whose provenance record names the attester.
It is still greppable, still counted, still listed in the
artefact's provenance — a codebase that attests everything
has said so in writing — but it buys accountability, not
grade. The language does not forbid trust; it forbids
*calling trust proof*, silently or otherwise.

**Evidence is a value.** `Evidence` is a first-class type:
bundles can be stored, passed, and re-derived
(`reproduce(ev) -> bool`, the language-level form of Bleed's
reproduce command). And evidence is load-bearing at
boundaries: **serialising a PROVEN value without its Evidence
demotes it to TESTING on the far side** (C-007b tie-in:
training-state and artefact serialisation is Cordon-native, so
the rule is enforceable where it matters). If it cannot be
re-derived, it cannot be claimed — including after a round
trip through a file.

## 4. Scoped provenance — PROVEN is bound to its scope

### 4.1 The scope triple is part of the type

A PROVEN value's type is `proven<S> T`, where the scope `S`
is the triple:

- **Verified-what:** the canonical identity of the claim as
  checked — the claim's canonical form and the checker that
  verified it (identity + version). "8 × 42 = 336, by
  execution, checker X v_n" — not "some arithmetic, somehow".
- **Evidence version:** the version of the estate the claim
  was checked against — the reproduction bundle's identity
  (atom-set hash / record hash / `bundle_id`), so "the
  estate" is a specific, hashable state of Pandora, not a
  moving target wearing one name.
- **Assumptions:** the premise set the derivation rests on —
  hashes of the premises and evidence items consumed,
  including the scopes of any PROVEN inputs. A derivation's
  assumptions are the union of its inputs' assumptions; the
  scope records them, so dependency is mechanical, never
  remembered or reconstructed after the fact.

Scopes are compared by the hash of their canonical form
(the same discipline as `bundle_id`). **Composition rule:**
two PROVENs compose only when their scopes are compatible —
shared premises at the same evidence version, assumptions
unioned into the result's scope. A function may be
scope-parametric (`proven<S> T -> proven<S> T`, the common
case: one scope flows through) or declare a scope join.
**Using a value outside its verified scope is a checker
error of the same class as a grade violation**: a fee
proven against record v3 does not discharge a requirement
stated against record v4, and a value proven under
assumption A does not discharge a context that has dropped
A. The diagnostic names both scopes, in the existing style:
`error: f:12:4: scope mismatch — value proven against
evidence <hash…> under assumptions {…}; this context
requires evidence <hash…>`.

### 4.2 Invalidation semantics — the premise rule across time

Scopes make the premise rule *temporal*. An invalidation
event is any of:

- a **premise changed** — the evidence version a scope
  names is superseded (an atom corrected, a record
  amended, a source replaced);
- a **proof revoked** — a Seal revoked, a bundle that now
  returns NOT_REPRODUCED on re-derivation, a checker
  withdrawn or its version discredited;
- an **assumption discharged falsely** — a premise in the
  assumption set is itself invalidated (which is how the
  fall propagates: transitively, by scope membership, not
  by anyone's memory of what depended on what).

**Effect:** every PROVEN whose scope contains the affected
premise demotes, transitively — anything proven *from* an
invalidated value falls with it. **Demotion target:
TESTING with an invalidation record** — never silent
erasure, and specifically never UNKNOWN (UNKNOWN means
"the estate affirms absence"; invalidation means something
different and more informative: *formerly verified, no
longer standing*). The record carries {was: `proven<S>`,
invalidated_by: event identity, at: timestamp, reason:
premise-changed | proof-revoked | premise-invalidated}.
That history is itself evidence — audits consume it,
reconciliation consumes it, training signals may consume
it — and it is why a demoted value is worth more than a
never-proven one, and is labelled differently from both.

**Re-promotion** happens only through a fresh introduction
form (§3) against the current evidence version —
re-derivation, per §4.3. Time does not heal a scope, and
attestation (§3) cannot re-promote: an author's name on a
fallen proof is still just an author's name.

### 4.3 The knowledge lifecycle — one system, drawn

This is where the language, Bleed, Seal and Pandora stop
being four artefacts and become one system. The estate is
*alive*: Pandora's atoms get corrected, sources are
superseded, Oasis reconciliations land, seals get revoked.
Scoped provenance is the mechanism by which a change in
the estate reaches the programmes and models standing on
it:

```
Pandora / Oasis            Bleed                 Seal
(evidence lives,     →     (re-derivation    →    (artefact-level
 versions mint on           engine: bundles       binding: a model's
 every correction)          name versions;        seal pins the
                            reproduce or          versions its
                            NOT_REPRODUCED)       claims stand on)
        │                        │                      │
        └──────────┬─────────────┴──────────────────────┘
                   ▼
        Invalidation registry — an event names the
        premise (hash) and its fate (superseded-by v′,
        or revoked). The toolchain enumerates every
        programme and artefact whose recorded scopes
        contain that premise (scopes live in provenance
        for exactly this reason — §3's listing discipline,
        extended through time).
                   │
        ┌──────────┴──────────┐
        ▼                     ▼
  Re-derivation:         Demotion:
  Bleed reproduces       value falls to TESTING
  against v′; success    with its invalidation
  mints a new bundle     record; dependent
  and a new scope.       PROVENs fall with it.
```

- **Programmes** hold `proven<S>` values; on an
  invalidation event touching S, the affected values are
  re-derived or demoted before they may serve as PROVEN
  premises again. A programme may *pin* an evidence
  version (continuing to run, honestly, on the old estate
  — its scopes say which estate, so the honesty is in the
  type) or *follow* the estate (accepting invalidation
  events as they come). Pinning is a declared choice, not
  a silent default.
- **Models** hold their measured claims the same way: a
  checkpoint's scoreboard row, carried inside its Seal,
  is a set of PROVENs bound to evidence versions and
  evaluation instruments. When the estate or an instrument
  moves, the row is re-measured or marked stale with its
  invalidation record — never silently carried forward
  into a new release's claims.
- **What exists vs what this designs:** reproduction
  bundles that name evidence versions exist (Bleed v1);
  Seal revocation exists and has been exercised (Seal v1).
  The invalidation registry and the scope scan are new
  machinery, staged in §9 (E2 records scopes from the
  start — cheap now, expensive to retrofit; E3 enforces).

### 4.4 Why this is Cordon's ground and not borrowed ground

The lifecycle is the difference. A theorem about a
programme does not get corrected by a better dictionary;
a claim about the world, checked against Webster 1913
today and a corrected estate tomorrow, *does*. AI-native
programmes consume living knowledge as premises — that is
what Pandora is *for* — so a language for them needs
provenance that survives contact with time: versioned,
scoped, revocable, and honest about its own history. No
precedent below has that problem, because none of them
prove claims against an estate that learns.

### 4.5 Precedent, cited honestly

- **Proof-carrying code** (Necula & Lee, 1996–97): code
  arrives with a machine-checkable proof; the consumer
  checks rather than trusts. Cordon inherits the posture —
  Evidence bundles, verification at the consumer — and
  differs in kind: PCC's proofs are static, produced once,
  about programme safety properties, and they do not
  expire. Cordon's evidence is about knowledge claims,
  versioned against a living estate, and revocable.
- **Refinement types** (Freeman & Pfenning, 1991; Liquid
  Haskell and successors): types refined by predicates,
  discharged by proof or solver. Cordon inherits status
  living in the type and composition discipline. The
  difference: a refinement predicate is a logical property
  decidable at check time; an epistemic grade is an
  *empirical* status earned by running a checker against
  the world, carrying provenance and subject to revocation.
  The type records an evidence relationship, not a theorem.
- **Taint / information-flow tracking** is the closest
  implementation cousin (grades propagate like taint, by
  weakest link), and **Rust's `unsafe`** is the closest
  social cousin (introduction forms as few, visible,
  auditable sites of trust) — both acknowledged as
  engineering ancestry in §3 and here.
- **What Cordon adds, precisely:** (1) AI-native
  authorship — model outputs as first-class TESTING
  citizens and model authors as first-class authors, in a
  language designed for both from the start; (2) the
  knowledge lifecycle — evidence that changes, with
  invalidation propagating transitively into programmes
  and models; (3) revocation as a first-class, recorded
  event with a demotion semantics that preserves history,
  rather than an operational afterthought. The territory
  not claimed: carrying proofs, refining types, tracking
  flow. Those are inherited, with thanks, by name.

## 5. Determinism as a language guarantee (principle 2)

A PROVEN grade is a claim about re-derivation, so the compiler
must police the inputs to proven derivations:

- **Nondeterminism is grade-capped.** Clock reads, unseeded
  randomness, and host-environment reads yield TESTING values
  at best; they cannot feed a proven derivation except through
  a proof step that pins what was observed (turning an
  observation into evidence, with its bundle).
- **Parallelism is honest about order.** `parallel for`
  exists today on OpenMP. Reductions whose result depends on
  scheduling order cannot carry PROVEN; ordered/deterministic
  reduction forms can. The checker knows the difference
  because the language says which is which — floating-point
  non-associativity is a fact the grade system respects
  rather than a surprise it ships (the toolchain already
  compiles with `-ffp-contract=off`; the design generalises
  that instinct into a rule).
- **Builds are hash-pinned.** Artefacts carry source hashes
  and toolchain-stage identity (Phase 2, P2 — the compiler
  emitting its own provenance). The stage2==stage3 fixpoint
  remains the standing proof that the compiler is what it
  claims to be; epistemic Cordon adds that each *programme's*
  claims are what *they* claim to be.

## 6. The core budget (principle 3)

The epistemic kernel v1 is deliberately small, and its size is
a stated, measurable budget — not a vibe:

- **3 additions to the type system:** the grade qualifier, the
  `Evidence` type, the `Refuted` outcome type. Scoped
  provenance (§4) is **not** a fourth: the scope triple rides
  on the grade qualifier and the Evidence value — it is data
  the proof step already produces, given a place in the type.
  If implementation shows it cannot ride, that is a budget
  breach to report, not to absorb silently.
- **2 constructs:** `prove … by …` and `attest`
  (demotion needs no construct; it is the default direction).
- **0 new runtime subsystems.** Proof steps call the checkers
  that already exist (AKI execution, Bleed/Pandora); the
  kernel is checker discipline plus the Evidence value.
- **Implementation budget:** the checker extension is targeted
  at ≤600 lines against the compiler's current 4,760 — and the
  kernel must be written **inside the bootstrap subset**, so
  the seed can still light the first build and the fixpoint
  argument still covers the whole compiler. If the kernel
  cannot fit the budget, the design shrinks, not the budget.
- **Growth rule:** anything beyond the kernel (status
  inference, per-element tensor grades, effects integration)
  enters only by demonstrated need from a named consumer, with
  fixpoint and compliance green — the lineage rule, applied to
  language features. Rejected designs are recorded in
  quarantine in this document's successors, not silently
  dropped.

## 7. Interop with the unmarked world

All existing Cordon is TESTING-grade by default and remains
valid. Migration is per-programme and opt-in in effect: a
programme gains PROVEN values only where it writes proof
steps. The two-tier risk is real and named (§8): the design's
answer is that the tiers are *the point* — the boundary
between what a programme merely computes and what it can
prove is exactly the information the language exists to
carry — but the boundary must be cheap to cross in the
honest direction (demotion free, grade-transparent libraries)
and impossible to cross silently in the other.

**The model's place in this is stated plainly:** a neural
network's outputs are TESTING by nature. No grade the
language offers can make a model's say-so PROVEN; only
execution and estate checks promote. The epistemic language
does not make Cordon the model more trustworthy by
declaration — it makes the *programmes around the model*
incapable of laundering its TESTING outputs into PROVEN
facts. That is the whole point, and the design says so
wherever it could be misread.

**What the Axiom does to interop.** Every boundary an
unmarked world touches is a grade boundary, and the Axiom
fixes the exchange rate in one direction only: foreign and
unmarked inputs — files, network reads, another language's
return values, a model's outputs — enter at TESTING (or
UNKNOWN where absence is the finding), and *no declaration
at the boundary can raise them*. A foreign library's
documentation, a header's promise, a schema's claim: all
attestations, all TESTING with their author's name on them.
Interop code that needs PROVEN on the far side of a boundary
must run a proof step on what crossed it. This makes FFI
honest by construction — and it means the size of a
programme's trusted surface is exactly the size of its
introduction-form list (§3), nothing more.

**What the Axiom does to the standard library's own
claims.** The stdlib is an author, and the Axiom binds
authors. A stdlib function may not *declare* its way to
PROVEN: a parser that returns `proven f64` by signature
alone is making an author-claim, and author-claims are
TESTING. A stdlib function earns a PROVEN return only by
containing an introduction form — executing the check
inside itself (a parser that validates by construction and
executes its round-trip is running an execution check; a
lookup that consults the estate is running an estate check)
— or it returns TESTING, attested by the library, like
everyone else. This is deliberately uncomfortable: it means
the stdlib's grade table (E3) is a list of *which functions
actually check*, not a list of which functions the library
team feels good about — and it retires patterns like the
`to_i64` zero-fallback not by style guide but by making
their dishonesty unwritable: a failed parse is a `Refuted`-
shaped outcome or a TESTING value, never a silent 0 wearing
a PROVEN costume.

## 8. The hard problems (named, not designed past)

- **Status inference burden.** If authors must mark too
  much, they will attest too much. The Axiom changes what
  that failure mode *is*: attestation cannot manufacture
  PROVEN, so the pressure that in other designs becomes
  silent grade inflation here becomes a measurable density
  of attested TESTING — visible in build output, reviewable,
  and never confused with proof. Mitigations in-design:
  grade transparency (most functions need no grade
  annotations at all), function-level rather than
  value-level granularity as the idiom, compile-time
  evaluation of the constant fragment. Full grade
  *inference* is research (E4), not v1 — v1 chooses
  explicitness and accepts the cost, because an inferred
  PROVEN that the author never saw is a silent promotion
  wearing a smarter costume.
- **Ergonomics cost of marking.** Every qualifier is noise
  until it catches something. The honest defence is the
  domain: Cordon programmes are disproportionately
  programmes whose outputs are *claims* (training data,
  evaluations, governance verdicts) — the marking tax is
  paid where the truth-value of the output is the product.
  For pure computation the tax is near zero (transparent
  grades, TESTING default).
- **Interop friction at scale.** A PROVEN-requiring API
  boundary around a large TESTING codebase creates pressure
  to attest at the boundary in bulk. Attestation's audit
  (§3) makes that pressure visible and attributable — each
  attested value carries a name — and, per the Axiom, bulk
  attestation still buys no grade: the boundary's PROVEN
  requirements can only be met by proof steps, so the
  pressure resolves into either real checking or an honest
  TESTING interface. Whether teams accept that discipline
  is an empirical question the staged rollout (§9) is
  designed to answer on the programme's own tools first.
- **Runtime cost of proof steps.** `prove … by check` is a
  service call; programmes that prove per-value in hot loops
  will be slow. Evidence caching (a bundle re-derives
  cheaply; identical claims re-use verdicts within a run) is
  engineering, scheduled in E3 — but the design does not
  pretend the cost is zero, and batch proof steps are the
  expected idiom for data pipelines.
- **Tensor grades.** A tensor is one value with millions of
  elements; per-element grades are research, whole-tensor
  grades are coarse (one bad element demotes a dataset).
  v1: whole-value grades only, with dataset-level proof
  steps (the ACE contamination diff is the living example of
  a batch-level check) as the intended pattern.
- **Scope granularity.** If every value carries a distinct
  scope, composition becomes a bureaucratic nightmare of
  near-miss mismatches; if scopes are too coarse, the
  binding means nothing. The design's bet: scopes are
  per-derivation-context, not per-value — a proof step
  mints a named scope, values derived under it share it,
  and the idiom is a handful of named scopes per programme
  (one per estate version actually consulted). Whether that
  granularity survives contact with real programmes is an
  E3 question, answered on the programme's own tools.
- **Invalidation churn.** A living estate updates often;
  naive propagation could demote half the world's PROVENs
  nightly. The design's answers are structural, not
  hopeful: version *pinning* is a declared, honest choice
  (§4.3); demotion is survivable by design (a demoted value
  still computes — it is TESTING, not deleted); and
  re-derivation is a batch operation with cached bundles,
  not a per-value ceremony. The residual risk is real:
  an estate that thrashes makes PROVEN chronically scarce,
  and the correct response is a better estate, not a
  quieter invalidation — the scarcity would be the system
  telling the truth about its evidence.
- **What PROVEN cannot mean.** PROVEN means "checked against
  the named estate by the named checker, reproducibly" — not
  "true in the world". An estate can be wrong (Pandora's
  atoms are Webster 1913, with its errors); the bundle names
  the estate precisely so the claim's strength is auditable.
  The language tracks *provenance of confidence*, and any
  reading stronger than that is a misreading this document
  explicitly disowns.

## 9. Staged implementation path (fixpoint at every step)

- **E0 — Design (this document).** Spec delta drafted against
  docs/LANGUAGE.md, marked PROPOSED; no compiler change.
  Sequenced after Phases 1–2 per the programme order.
- **E1 — Checker-only grades.** The checker tracks
  (base type, grade) pairs; the premise rule is enforced;
  promotion exists only as compile-time evaluation of the
  constant fragment; `attest` exists from the start so the
  honest alternative to proof is always available — and
  always lands at TESTING. No runtime representation, no
  `prove … by check`. First consumer: a
  programme whose claims are constants and derivations —
  the certification arithmetic is the natural pilot.
  Acceptance: fixpoint green; the pilot's previously-silent
  failure modes (the `to_i64` zero-fallback pattern) become
  checker errors or explicit TESTING.
- **E2 — Runtime proof steps.** `prove … by execution` and
  `prove … by check(source)` land with `Evidence` as a
  runtime value and `Refuted` outcomes. **From the first
  day, bundles record the full scope triple (§4.1)** —
  verified-what, evidence version, assumptions — even
  though type-level scope enforcement waits for E3:
  recording is cheap now and effectively impossible to
  retrofit onto evidence already issued. **Dependency:**
  Bleed-in-Cordon (Phase 2, M3) — the language calls the
  checker the migration already built; Phase 3 does not
  re-implement it in the compiler. Acceptance: Bleed's own
  eval sets (33/33 foundation, 62/62 unfamiliar,
  false-PROVEN 0) reproduced through language-level proof
  steps with identical verdicts.
- **E3 — Library grades + determinism enforcement +
  scoped provenance.**
  Standard-library grades published (parsers return TESTING
  or explicit failure — the zero-fallback pattern retired by
  design, not by discipline); nondeterminism grade-caps
  enforced; evidence caching; **scope enforcement at the
  checker (scope mismatch is an error, §4.1) and the
  invalidation registry live (§4.3), with demotion-with-
  record as the default lifecycle outcome.** Acceptance: the Phase 2
  migrated tools (Seal, certification, measurement) compile
  and run under grades with attestation counts reported and
  reviewed — the programme's own tools are the ergonomics
  experiment.
- **E4 — Research, unsequenced:** grade inference; tensor
  element grades; integration with the spec's effects and
  ownership work (Phase 2, B4/P4) toward programmes that can
  prove structural claims (a training programme that cannot
  touch a frozen set — as a theorem, not a procedure).

## 10. What this is not

Not a claim that any of E1–E4 exists. Not a schedule. Not a
reason to slow Phases 1–2, whose migrations give this design
its checkers, its standard library, and its first consumers.
The north star's job is narrower and more valuable: when a
Phase 2 decision could be taken two ways, the way that keeps
this design possible is the right one — JSON, hashing and
signing land in the runtime (M1/M2 prerequisites) *because*
proof steps will need them; Bleed migrates before its
consumers (M3 before E2) *because* the language intends to
call it. The language of the century, if Cordon becomes it,
will not be the one with the most features. It will be the
one in which a programme cannot lie about what it knows —
and can prove it.
