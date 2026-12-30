# The Epistemic Language — design for Phase 3

Status: DESIGN (the Language Programme's north star; no
implementation is claimed by this document). Proposed by Matei;
adopted by Andrei 2026-12-30 00:02 ("So then do it") and refined
by him the same night (00:06–00:07). It is Phase 3 of the Language
Programme: Phases 1–2 (`PURITY-AUDIT.md`, `LANGUAGE-PROGRAMME.md`)
make the tree pure Cordon; this design is what the purity is
*for*.

## 1. The idea

Cordon programmes should know, at the level of types, **how much
their claims are worth** — and the compiler should refuse a
programme that spends a claim at a value it has not earned.

Every value that carries a claim carries an epistemic status:
**PROVEN**, **TESTING**, or **UNKNOWN** — with **CONTRADICTED**
as a first-class verdict beside them (a claim proven false is
knowledge, not an absence of knowledge). A function that requires
verified evidence declares that requirement in its signature; a
programme that tries to pass it an unverified claim **does not
compile**, and the error names the proof step that would earn the
status being spent. The compiler is placed on the side of the
truth — not by judging truth, which it cannot do, but by policing
the *use* of evidence, which it can.

The design grows directly out of machinery the programme already
runs: Bleed marks claims at runtime and has never returned a
false PROVEN across its adversarial evaluations; Seal binds an
artefact's provenance to it, hash-bound and revocable; AKI earns
status by execution. Phase 3 promotes that discipline from
tooling into the language itself.

## 2. The axiom

Andrei (2026-12-30 00:06), foundational and verbatim:

> "The crucial distinction is that a type can enforce how
> evidence is used, but it cannot magically establish that the
> evidence is true. AKI and reproducible verification still have
> to earn that status."

Consequences, which the design treats as laws:

1. **The type system never creates PROVEN.** It propagates status
   through composition, requires status at boundaries, and demotes
   status on invalidation. Creation is not among its powers.
2. **PROVEN has introduction forms, and only introduction
   forms.** A value becomes PROVEN at exactly one kind of
   boundary: a *verified proof step* — today three exist:
   - **AKI execution** — the claim was computed by a trusted
     executor and the execution is recorded;
   - **Bleed reproduction** — the claim ships with a reproduction
     bundle and the bundle *re-derives* the verdict against the
     preserved evidence;
   - **a sealed artefact check** — the value comes from an
     artefact whose Seal verifies (signature, registry, no
     revocation) at load.
   The list is closed and governed: a new introduction form is a
   new verified checker plus a recorded decision — the same
   gravity as adding a trusted key to Seal's registry.
3. **Author assertion is not an introduction form.** An author —
   human or model — may *claim* provenance; the claim enters as
   TESTING, with the author's name on it. Aspiration is not
   evidence, and the language makes that structural rather than
   a matter of reviewer vigilance. This is the clause that makes
   the system safe under AI authorship: a fluent, confident,
   wrong author cannot annotate its way to PROVEN.

## 3. The status lattice and composition

- **PROVEN** — earned by an introduction form, within a scope
  (§4). **TESTING** — asserted, sourced, or derived from anything
  less than PROVEN premises. **UNKNOWN** — no evidence either
  way; the honest default for anything unexamined.
  **CONTRADICTED** — a checker has proven the claim false; it is
  a terminal, useful state: contradicted claims serve as
  counter-evidence and may never serve as premises.
- **The premise rule** (Bleed's rule, promoted): *a TESTING claim
  cannot parent a PROVEN one.* Generally: the status of a derived
  value is the weakest status among its premises, unless a proof
  step intervenes and re-earns the derivation itself. Derivation
  is not laundering.
- **Runtime boundary states are distinct from compile-time
  statuses**, per the standing Four-States doctrine (UNKNOWN,
  UNVERIFIED, UNAVAILABLE, DENIED are four different states): if
  a checker is unreachable at the moment a proof step is needed,
  the outcome is UNAVAILABLE — which blocks or defers, and never
  silently degrades into a pass. A governance refusal is DENIED,
  reported as DENIED. The type system names these rather than
  folding them into UNKNOWN, because a programme that cannot tell
  "no evidence" from "the verifier is down" will eventually treat
  the second as the first.

## 4. Scoped PROVEN

Andrei (2026-12-30 00:07), verbatim:

> "I'd also bind a PROVEN value to its scope: exactly what was
> verified, against which evidence version, under which
> assumptions. A changed premise or revoked proof must
> invalidate it."

A PROVEN value therefore carries its **scope triple**:

1. **What exactly was verified** — the claim, as stated, not a
   paraphrase of it;
2. **Against which evidence version** — the content hash of the
   evidence set the proof step consumed (Pandora's atoms at a
   recorded state, an execution trace, a sealed manifest);
3. **Under which assumptions** — the named premises the proof
   itself relied on.

Two PROVENs from different scopes are different types for
composition purposes. Using a value outside its verified scope —
a wider claim than was checked, a newer evidence version than was
pinned, an assumption the context doesn't hold — is a compile
error of the same class as spending TESTING where PROVEN is
required. Scope is not metadata *about* the type; it is part of
the type.

## 5. Invalidation and the knowledge lifecycle

A changed premise or a revoked proof **invalidates** every PROVEN
bound to it — **transitively**: anything proven *from* an
invalidated value falls with it (the premise rule, applied across
time). The demotion target is **TESTING, with an invalidation
record** — never silent erasure. "This was proven, against that
evidence, and here is why it fell" is itself evidence, and the
record is append-only.

This is where the design meets the living estate. Evidence in
this programme *changes*: Pandora corrects an atom; Oasis
reconciles two sources and supersedes one; a Seal is revoked; an
issuer key is revoked. Each such event is an invalidation source,
and the design requires the propagation path to be enumerable:
the fetch and proof logs must be able to answer "what PROVENs,
in which programmes and artefacts, were bound to this evidence
version?" — the blast radius is a query, not an investigation.
A dependent PROVEN then has exactly two honest futures:
**re-derive** against the new evidence version (Bleed
reproduction is the mechanism) or **demote**, with the record.

Precedent, cited honestly (§10 develops it): proof-carrying code
and refinement types are the ancestors. Neither has this section,
because neither was designed for evidence that lives and changes
after the programme is written.

## 6. Programmes as their own evidence

A compiled Cordon programme is deterministic and hash-pinned —
the toolchain already proves this of itself every build, in the
stage2 == stage3 fixpoint: a programme that reproduces itself
byte-for-byte is the embryo of the idea. Phase 3 generalises it:
a compiled artefact carries an **evidence manifest** — the scope
triples of every PROVEN the programme consumed, the checker
versions that vouched for them, and the build's own hash — in
human-readable form, bound to the artefact the way Seal binds a
model's provenance today. Seal is this section's artefact-level
instance, already live; the design makes it a property of
programmes generally.

## 7. A small frozen core, with a budget

The epistemic machinery lives in the language's **core**, and the
core is deliberately small and frozen:

- The core's epistemic surface is fixed at: the status lattice
  (§3), the composition rules, the scope triple (§4),
  invalidation semantics (§5), and the closed list of
  introduction forms (§2). That is the whole budget.
- The core changes only by governed amendment — a recorded
  decision of the same weight as an ADR — never as a side effect
  of library work. Domain primitives (LANGUAGE-PROGRAMME §6)
  grow *outside* the core and may not amend it by accretion.
- Smallness is a security property here: the part of the
  language a reviewer must trust absolutely should be small
  enough to actually review.

## 8. One text, two readers

Cordon source is read identically by humans and by models — the
model is being raised *in* this language (it writes Cordon,
executes it, verifies the result), and the human reviews the
same text the model wrote. The design therefore requires:
epistemic marks are part of the programme text or its hash-bound
manifest, in plain legible form — never in a sidecar channel that
can be detached, and never encoded in a form one reader can see
and the other cannot. Status that can be lost in transit is
status that will be.

## 9. What this design is not

- It does not claim types establish truth (§2 — the axiom cuts
  the other way).
- It does not replace AKI, Bleed, Seal or Pandora; it is their
  promotion into the language, and each keeps its own evidence
  standards.
- It is not a schedule. Phase 3 research begins from a pure tree;
  §11 separates what can be built now from what is genuinely
  research.

## 10. Precedent, honestly

- **Proof-carrying code** (Necula & Lee): mobile code arrives
  with a formal proof that a small checker validates before
  execution. Cordon takes the shape — evidence travels with the
  artefact, checking is cheap and mechanical — and notes the
  difference: PCC's proofs are about a fixed safety policy,
  checked once, in a world where the specification does not
  change underneath the proof.
- **Refinement types** (Liquid Haskell and kin): types carry
  logical predicates, discharged at compile time. Cordon takes
  the compile-time refusal as its enforcement shape, and notes
  the difference: refinements are proven against the programme's
  own logic, not against a living external evidence estate.
- **Cordon's unclaimed ground** is the intersection neither
  ancestor occupies: (1) **AI-native authorship** — the typical
  author is a model whose failure mode is fluent invention, so
  the discipline is designed against its own author (§2.3);
  (2) **the knowledge lifecycle** — evidence lives in Pandora
  and Oasis and is corrected after programmes are written (§5);
  (3) **revocation propagation** — proofs, keys and sources can
  be revoked, and the revocation flows into everything built on
  them. Claiming the whole territory would be exactly the kind
  of unscoped claim this language exists to refuse.

## 11. Hard problems, named

The design's open problems, stated rather than smoothed over:

1. **Marking ergonomics.** If every claim needs a visible mark,
   programmes drown in annotation and authors route around the
   system. The pressure is toward inference and sensible
   defaults — which collides with problem 2.
2. **Status inference.** The compiler may *infer* status by
   propagation (a value derived from TESTING premises is
   TESTING) and may demote on its own motion. It may never infer
   its way *upward*: an inference that manufactures PROVEN is
   the type system committing the fraud it exists to prevent.
   Where the line between propagation and manufacture sits, for
   each construct, is the design's central technical problem.
3. **Interop with unmarked code.** The tree's existing Cordon
   (248 files) is unmarked. Boundary semantics sketched, not
   settled: unmarked code compiles in a legacy mode; values
   crossing from it into epistemic code enter as TESTING with
   provenance "unmarked legacy" — visible, honest, and never
   silently PROVEN. Migration of the standard library is a
   programme of its own.
4. **Evidence-version identity.** A scope pins "the evidence
   version" — but what granularity? A whole Pandora snapshot is
   coarse and stable; per-atom versions are precise and churn.
   The choice decides how often invalidation fires and how much
   re-derivation costs. Unsettled; likely per-claim dependency
   sets (the proof step records exactly the atoms it read —
   Bleed bundles already do this at runtime).
5. **Revocation storms.** A popular source's correction could
   demote thousands of dependent PROVENs at once. That is the
   system working — but re-derivation queues, priorities, and
   the difference between "demoted, re-deriving" and "demoted,
   abandoned" need semantics, not adjectives.
6. **Checker availability at compile time.** Proof steps need
   checkers; checkers are services and files that can be absent.
   §3's UNAVAILABLE state must have compile semantics (refuse?
   defer with a recorded obligation?) that cannot decay into a
   quiet pass.
7. **Scope bookkeeping cost.** Scope triples on every PROVEN,
   manifests on every artefact: the runtime and storage cost is
   real, and the design owes measurements before it owes
   mandates.

## 12. Implementable now vs research

**Implementable now** — at library level, in today's Cordon,
without compiler changes:

- The Bleed discipline as a Cordon library: claim values that
  carry status + scope triple + reproduction bundle, with the
  premise rule enforced by construction in the library's
  combinators (a TESTING input cannot be fed to a PROVEN-only
  combinator without an explicit, recorded proof step).
- Invalidation records as an append-only structure, and
  demote-with-record as a library operation.
- Seal's artefact manifests as the template for programme
  evidence manifests (§6), produced by the build tooling.
- A checker pass over library-marked code that refuses the
  premise-rule violations a library alone cannot make
  unrepresentable — the prototype of compile-time refusal,
  honest about being a pass and not yet the type system.

**Research** — compiler and language work, Phase 3 proper:

- Native status types with compile-time refusal as a property
  of the type checker, not a pass.
- Status inference within §11.2's law.
- Lifecycle propagation into *compiled and running* artefacts:
  the Seal guard re-verifying at load is the primitive ancestor;
  the general mechanism — an artefact that learns its evidence
  moved, and demotes itself — is open design.
- The legacy-interop migration (§11.3) at standard-library
  scale.

## 13. The one-sentence version

**Cordon is the language where a claim carries its evidence, a
programme carries its provenance, and nothing — author, model or
compiler — can promote a claim it has not earned.**
