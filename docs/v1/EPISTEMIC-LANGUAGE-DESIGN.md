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
  makes interop survivable (§6): all existing code is valid,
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
  §7) from becoming a tax on every call.

**Demotion is free and silent-safe; promotion is never
implicit.** Using a PROVEN value where TESTING is expected
needs no ceremony (weakening cannot manufacture truth).
Raising a grade happens only through §3.

## 3. Proof steps — the only doors upward

Exactly three, each explicit and visible in the source:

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
3. **Compile-time proof of the constant fragment.** Arithmetic
   and logic over literals and PROVEN constants is evaluated
   by the compiler itself (the compiler as AKI for constants),
   so `8 * 42` in a proven context is PROVEN by construction —
   and `8 * 42 = 328` as a *claim* is refutable at compile
   time. This is the only promotion with no runtime cost, and
   it is deliberately narrow: the constant fragment only.

**The deliberate act: `assert_proven(e)`.** A human (or a
model author) may take responsibility for a claim the
machinery cannot check. This is permitted — the principle
allows an explicit, visible act — and it is *audited*:
assertion sites are greppable by construction, counted by the
toolchain, and listed in the artefact's provenance (§4). A
codebase that asserts everything has said so in writing, in
its own build output. The language does not forbid trust; it
forbids *silent* trust.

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

## 4. Determinism as a language guarantee (principle 2)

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

## 5. The core budget (principle 3)

The epistemic kernel v1 is deliberately small, and its size is
a stated, measurable budget — not a vibe:

- **3 additions to the type system:** the grade qualifier, the
  `Evidence` type, the `Refuted` outcome type.
- **2 constructs:** `prove … by …` and `assert_proven`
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

## 6. Interop with the unmarked world

All existing Cordon is TESTING-grade by default and remains
valid. Migration is per-programme and opt-in in effect: a
programme gains PROVEN values only where it writes proof
steps. The two-tier risk is real and named (§7): the design's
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

## 7. The hard problems (named, not designed past)

- **Status inference burden.** If authors must mark too
  much, they will `assert_proven` too much, and the audit
  trail becomes the only defence. Mitigations in-design:
  grade transparency (most functions need no grade
  annotations at all), function-level rather than
  value-level granularity as the idiom, compile-time proof
  of the constant fragment. Full grade *inference* is
  research (E4), not v1 — v1 chooses explicitness and
  accepts the cost, because an inferred PROVEN that the
  author never saw is a silent promotion wearing a smarter
  costume.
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
  to assert at the boundary. The assertion audit (§3) makes
  that pressure visible; whether visibility suffices is an
  empirical question the staged rollout (§8) is designed to
  answer on the programme's own tools first.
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
- **What PROVEN cannot mean.** PROVEN means "checked against
  the named estate by the named checker, reproducibly" — not
  "true in the world". An estate can be wrong (Pandora's
  atoms are Webster 1913, with its errors); the bundle names
  the estate precisely so the claim's strength is auditable.
  The language tracks *provenance of confidence*, and any
  reading stronger than that is a misreading this document
  explicitly disowns.

## 8. Staged implementation path (fixpoint at every step)

- **E0 — Design (this document).** Spec delta drafted against
  docs/LANGUAGE.md, marked PROPOSED; no compiler change.
  Sequenced after Phases 1–2 per the programme order.
- **E1 — Checker-only grades.** The checker tracks
  (base type, grade) pairs; the premise rule is enforced;
  promotion exists only as compile-time proof of the constant
  fragment plus audited `assert_proven`. No runtime
  representation, no `prove … by check`. First consumer: a
  programme whose claims are constants and derivations —
  the certification arithmetic is the natural pilot.
  Acceptance: fixpoint green; the pilot's previously-silent
  failure modes (the `to_i64` zero-fallback pattern) become
  checker errors or explicit TESTING.
- **E2 — Runtime proof steps.** `prove … by execution` and
  `prove … by check(source)` land with `Evidence` as a
  runtime value and `Refuted` outcomes. **Dependency:**
  Bleed-in-Cordon (Phase 2, M3) — the language calls the
  checker the migration already built; Phase 3 does not
  re-implement it in the compiler. Acceptance: Bleed's own
  eval sets (33/33 foundation, 62/62 unfamiliar,
  false-PROVEN 0) reproduced through language-level proof
  steps with identical verdicts.
- **E3 — Library grades + determinism enforcement.**
  Standard-library grades published (parsers return TESTING
  or explicit failure — the zero-fallback pattern retired by
  design, not by discipline); nondeterminism grade-caps
  enforced; evidence caching. Acceptance: the Phase 2
  migrated tools (Seal, certification, measurement) compile
  and run under grades with assertion counts reported and
  reviewed — the programme's own tools are the ergonomics
  experiment.
- **E4 — Research, unsequenced:** grade inference; tensor
  element grades; integration with the spec's effects and
  ownership work (Phase 2, B4/P4) toward programmes that can
  prove structural claims (a training programme that cannot
  touch a frozen set — as a theorem, not a procedure).

## 9. What this is not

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
