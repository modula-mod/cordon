# Cordon Code — Charter

**Status: founding charter, 2026-12-30.** Domain architecture: Andrei,
2026-12-30 00:28 (`CORDON-DOMAINS.md` in the programme record) —
*"expand Cordon through specialised domains rather than forcing one
small model to master everything simultaneously."* Founding rulings:
Andrei, 2026-12-30 00:29 (§2, §3, §5). Converges with the 2026-12-29
domain decision: coding intelligence for private codebases, starting
with our own; the compiler as the perfect verifier.

**Cordon Code is the first domain programme and the first practical
specialist.** Its purpose: a model that can reliably *write, debug and
verify programs* — first in Cordon itself, then in the codebases it is
given — where every claim of correctness is backed by mechanical
evidence, not by the model's confidence.

---

## 1. Inheritance — what Cordon Code is, mechanically

Cordon Code is **not a new model**. It is the shared Cordon backbone
plus a Code adapter set, in the Cordon Nova construction
(`docs/v1/CORDON-NOVA.md` v1.0):

- **Backbone, inherited byte-identically.** The current verified
  backbone (19,692,080 parameters; L6 / D512 / H8 / MLP 1408; BPE-768;
  W128) is copied, never transformed. `sha256(child backbone) ==
  sha256(parent model.cinf)` is asserted at generation and re-checked
  at verification. No learned parameter of the parent is altered,
  anywhere, for any reason.
- **Adapters, the domain's only unique parameters.** Low-rank pairs
  (rank r = 8) on the attention output projection `wo` and the FFN
  down-projection `w2` of every layer — 23,552 parameters per layer,
  **141,312 in total, 0.72% of the backbone**. The effective matrix is
  `W + B·A` with the backbone `W` frozen; adapters are the only thing
  Code training ever writes.
- **Zero-delta at birth, by law.** The output-side factor `B` is exact
  zeros at birth, so every effective delta is exactly the zero matrix
  (measured max |delta| = 0, recorded on the birth certificate). A
  newborn Cordon Code behaves *identically* to its parent — proven
  end-to-end in the Nova prototype: byte-identical generations on 135
  probe items. Specialisation is development, never damage.
- **Birth is a governed, recorded act.** A birth certificate records
  the parent manifest hash, the adapter seed and geometry, and the
  measured zero-delta. Generation inputs are the parent lineage, the
  domain identity and a character descriptor hash — never private
  conversation content (Pandora shared / Nodus private, never merged).

**Governance and marking.** A Code artefact is **EXPERIMENTAL by
default** and is marked so wherever it is recorded. The Seal tool
refuses canonical seals for experimental checkpoints — there is no
override — so a Code burst checkpoint cannot present itself as proven.
The **Lineage Doctrine** applies in full: a rejected or unimproved
candidate never silently becomes the parent of the next generation;
the canonical lineage advances only on *demonstrated improvement AND
approval*. Code training proceeds by ACE bursts from the canonical
parent, each burst checkpoint quarantined as EXPERIMENTAL until its
measures (§6) earn it more.

**An honest inheritance note.** The domain inherits the backbone's
limits as well as its skills. The backbone's atomic arithmetic is
still being taught (the atomic programme); a Code adapter trained on
a backbone that slips on constants will write code that slips on
constants — the atomic programme's own code probes show exactly this
failure shape (§4). Cordon Code's heavy training therefore sequences
*behind* atomic mastery, and this charter's first steps (§8) are the
ones that do not depend on it.

---

## 2. Founding rule I — validity is not correctness

Andrei, 2026-12-30 00:29:

> *"The compiler proves that a program is valid, not that it is
> correct. Tests, property checks and independent specifications
> must establish behaviour."*

The verify loop therefore has **distinct tiers, separately reported,
never merged into one number**:

| Tier | Question | Established by |
|---|---|---|
| **V — Validity** | Does it compile? | The self-hosted Cordon compiler (`check`) |
| **C1 — Spec behaviour** | Does it do what an *independent* specification says? | Tests derived from the spec (§3) |
| **C2 — Properties** | Does it hold the spec's invariants on generated inputs? | Property checks stated from the spec |
| **C3 — Transfer** | Does it behave on shapes and suites it has never seen? | Held-out suites (§3) |

A compile pass is evidence of Tier V and of *nothing else*. No
measure, dashboard, scoreboard row or claim produced by this
programme may present a validity result as a correctness result. The
compiler is a perfect oracle for validity — tireless, deterministic,
incorruptible — and that is exactly why its verdict must never be
allowed to impersonate the harder verdicts it cannot give.

**The curriculum consequence.** Because Tiers V and C1 are mechanical,
code training data can be *generated and verified at scale without
human labels* — the one domain where the teacher never sleeps and
never bluffs. The loop is: **write → compile → run against the
independent specification → the verdict is the teacher.** But the
loop's honesty is entirely in the independence of the specification
side, which is the next rule.

---

## 3. Founding rule II — no self-graded homework

Andrei, 2026-12-30 00:29:

> *"A model must never earn a pass simply by generating tests that
> approve its own code."*

The judging side of every Cordon Code measurement must be
**independent of the generator**:

- **Spec-first tests.** Tests and property checks are derived from
  the specification *before or apart from* the implementation.
  Whoever (or whatever) writes the code does not write its judge.
- **Held-out suites.** Evaluation suites are sealed against the
  generator: the generator never sees their items, shapes or expected
  values (the contamination discipline of §6 applies).
- **Mutation qualification.** A test suite earns the right to approve
  only by demonstrating it can *reject*: deliberately mutated
  (broken) versions of a correct program must fail the suite. **A
  suite that lets a mutant survive approves nothing — mutation
  survival invalidates the suite, not the program.** Every suite used
  by this programme carries a measured mutant-kill rate, reported
  beside any pass it grants.
- **Separate scores.** Where the model writes both code and tests as
  an exercise, the two are scored separately. The code's pass comes
  only from the independent side; the tests are themselves graded —
  by the mutation qualification above.

The same distinction governs this domain's use of Pandora:
**a citation proves what a source *says*, not that the source is
*right*.** Provenance is not correctness. A retrieved passage enters
an answer as evidence of its source's claim; correctness is earned
only by corroboration (provenance-independent sources agreeing) or
reproduction (AKI execution, Bleed re-derivation) — the Bleed paths,
with their marks intact.

---

## 4. The measured baseline — where Cordon Code actually starts

Cordon Code starts from a real, small, *measured* capability. Not
zero, and not hype.

**The V2 curriculum gate** (`docs/v1/V2-CURRICULUM-GATE.md`) included
a code family — *write a Cordon function from a spec* — over 11
trained shapes (affine, const, two-arg, double, square, max/min,
scale_add3) with 4 held-out shapes (clamp, cond_add, triple_sub,
sum_scale):

| Measure | Result |
|---|---|
| Trained shapes (fit probe) | **15/15** |
| Unseen shapes (variation probe) | **8/16** |

**The atomic programme** re-probes code at every stage as a
preservation discipline (bar: code-fit ≥ 13/15, code held at its gate
level; code replay is mandatory in every mix). After the place-value
a1 burst: fit **13/15**, full 31-item set 23/31 → 21/31, unseen shapes
**8/16 — item-identical to the gate**. Andrei's ruling (2026-12-29
23:00): the fit dip is token-level slips on constants (`return x + 2`
produced as `x + 28`) — **noise, not structural erosion** — and the
unseen-shape transfer did not move at all.

**The honest reading.** The backbone has learned the *form* of
spec→function writing and transfers to half of unseen one-function
shapes. It has not learned to be careful with constants, it has never
debugged anything, and nothing in these numbers speaks to multi-
function programs, real codebases, or repair. That is the floor the
domain builds from — measured, named, and printed here so that every
later claim can be compared against it.

---

## 5. The milestone — the first practical specialist

Andrei, 2026-12-30 00:29:

> *"Make Cordon Code our first practical specialist: capable of
> reading the actual Modula codebase, proposing patches, compiling
> them and producing independent evidence. Human approval remains
> the final release authority."*

The milestone, chartered exactly: **Cordon Code reads the real
Modula codebase → proposes patches → compiles them → produces an
independent evidence pack per patch → Andrei approves or rejects.
Nothing auto-merges. Nothing auto-deploys.** The model's authority
ends at the proposal; the release authority is human, named, and
final.

### The evidence pack — required contents

An approver must be able to judge a patch from its pack alone. A
pack missing any item is not submittable.

1. **The diff** — complete, against a named base revision.
2. **Intent** — what the patch is for, in the proposer's words, and
   the specification or issue it answers.
3. **Validity evidence** — the compile log (Tier V), exact commands,
   toolchain identity.
4. **Independent behaviour evidence** — test results from the
   independent side (§3): which suites, their mutant-kill rates,
   pass/fail counts, and the failing cases verbatim if any.
5. **Property evidence** — the spec invariants checked and their
   outcomes (Tier C2), or an explicit statement that none were
   checkable and why.
6. **Scope statement** — what the patch touches, what it deliberately
   does not touch, and known interactions.
7. **What this pack does NOT prove** — the unproven remainder, stated
   by the proposer: behaviours untested, assumptions unexamined,
   tiers not reached. (A pack that claims completeness fails review
   on that ground alone.)
8. **Rollback** — the exact reversal of the patch.

### The dogfooding ladder

Per the 2026-12-29 domain decision, in order, each rung earned by
the previous one's evidence: **Andrei's daily use → programme
dogfooding (the Cordon repo itself, then Modula's) → a free friendly
pilot (a dev shop with IP-sensitive code) → a paid pilot → a Modula
team subscription.** The milestone above is rung two. No rung is
skipped because a demo went well.

### Privacy — what the domain may read, and what it may never read

Private code never leaves our infrastructure; the domain runs on our
own machines, and code content has no egress route.

- **May read:** the Cordon repository and the Modula repositories
  (server, native, web) on our own infrastructure, at named
  revisions, for the milestone's work.
- **May never read — refused by construction, not by policy:** any
  credential, `.env` file or key material; the Seal issuer key and
  trust material; user data stores; Nodus-private content. The
  reader is built with an allowlisted path set and no code path to
  the refused classes — the same architectural standard as the Nova
  generator's privacy boundary and the internet gateway's query
  composer.

---

## 6. Curriculum and measures

The code curriculum is **proof-ordered** (the doctrine of
2026-12-30: arithmetic → code → sourced fact → judgement; inside
code, the same ladder):

| # | Family | The skill | Primary measures |
|---|---|---|---|
| 1 | **Compile** | Produce code that is valid: syntax, types, the language's discipline | Tier V rate on generated items |
| 2 | **Complete** | Write a function/program to an independent spec | Tier C1 pass rate; unseen-shape transfer (C3) |
| 3 | **Repair** | Given a program and a failing independent test, find and fix the defect | Repair success rate; regressions introduced (must be ~0) |
| 4 | **Verify** | Judge *others'* programs: predict the verdict, find the counterexample | Verdict accuracy vs the mechanical truth; counterexample validity |
| 5 | **Explain** | State what a program does and what its evidence does and does not prove | Human-rated accuracy; the NOT-proven statement's completeness |

Families are introduced in this order and a family's difficulty rises
only after generalisation to unseen shapes is demonstrated — the
atomic programme's discipline, inherited whole.

**Contamination discipline.** Every training or curriculum item is
diffed against all sealed sets (certification, gate, public
instrument) with the ACE structure + shape diff before admission; a
collision aborts the item and is recorded. Our own repositories are
training-legitimate *except* where they collide with sealed
instruments. **The certification's code-generation exclusion stands**
— it is flagged for post-V2 review, and this programme respects it
until Andrei rules otherwise: no certification claim is made from
code-generation results in the meantime.

**Reporting discipline.** Every result is reported per tier (§2),
with the judging suite's mutant-kill rate (§3) beside any pass, and
the baseline of §4 as the comparison. A number without its tier is
not a result this programme publishes.

---

## 7. The verified-generation harness — design

The engine of the curriculum is a harness that manufactures
*verified* code items. Its stages, with the independence rule built
into the plumbing:

1. **SPEC** — a specification is drawn (procedurally, or from a real
   codebase task): inputs, expected behaviour, invariants. The spec
   is the single source both sides derive from — separately.
2. **GENERATE** — a candidate program is produced (template, teacher,
   or the model itself). The generator sees the spec's *statement*,
   never the held-out tests or expected values.
3. **VALIDITY** — the self-hosted compiler checks the candidate
   (Tier V). Failure → rejected, reason `CHECK_FAIL`.
4. **INDEPENDENT TEST** — tests derived from the spec by a separate
   path (independent implementation of the expected behaviour) are
   run against the candidate (Tier C1). Failure → rejected, reason
   `OUTPUT_MISMATCH` / `RUN_FAIL`.
5. **PROPERTY** — the spec's invariants are checked on generated
   inputs (Tier C2). Failure → rejected, reason `PROPERTY_FAIL`.
6. **SUITE QUALIFICATION** — the item's suite is mutant-tested
   (§3): mutants of the candidate must die. A surviving mutant →
   the *suite* is rejected, reason `SUITE_UNQUALIFIED`, and the item
   is not admitted on that suite's word.
7. **CONTAMINATION** — structure + shape diff against the sealed
   sets. Collision → rejected, reason `CONTAMINATION_COLLISION`.
8. **ADMIT** — the item enters the dataset with its full verdict
   record: spec, candidate, tier results, suite kill rate, diff
   result. **Rejected items are kept with their reasons** — they are
   the Repair family's raw material and the programme's honesty
   record. The admission ledger, not the admitted subset, is the
   dataset's true description.

## 8. First steps — done, and what waits

**Done with this charter (light, no contention with the atomic
programme):**

- This charter, with the founding rules recorded as Andrei stated
  them.
- The harness of §7 prototyped end-to-end at sample scale
  (procedural specs over the gate's own shape families, trained and
  held-out alike; the prototype lives outside the repo tree at
  `/root/cordon-code-sample/` — prototype tooling in Python, named
  as such; a Cordon port is owed under the compliance programme
  before any of it enters the tree).
- **Sample run, admission statistics** (seeded, deterministic;
  evidence in `/root/cordon-code-sample/out/`, stats sha256
  `3a295d13…` and `a43020ee…`): the harness generated **78 candidates**
  across the gate's 13 shape families (9 trained + 4 held-out,
  6 each). **72 admitted** (Tier V + Tier C1). **6 rejected, all
  `CHECK_FAIL`, all one family:** the prototype renderer emitted
  `else if` chains for *clamp*, which Cordon's grammar rejects
  (`expected '{', found 'if'`) — a defect in the harness's own
  template, caught by the validity leg and by nothing else, which is
  what the leg is for. Six planted syntax defects were **6/6 caught**
  at Tier V. **Mutant qualification: 69/72 suites killed their
  mutant; 3 suites — all *cond_add* — let the mutant survive**
  (`x > 0` → `x >= 0` is distinguishable only at x = 0, and those
  suites' random inputs never drew 0). Per §3 those 3 suites stand
  recorded **UNQUALIFIED**: the admissions rest on V + C1, and the
  programme does not pretend otherwise. Follow-up run with the two
  repairs — clamp re-rendered with nested conditionals, *cond_add*
  re-suited with the spec's boundary inputs (0, ±1) — **6/6 admitted
  and 6/6 mutants killed in both families.** Combined: 90 candidates,
  84 admitted, and after repair every admitted item's suite is
  mutation-qualified. Both defects the sample exposed were in the
  harness's own tooling, and both were caught by the harness's own
  discipline — the design working as chartered, on its first run,
  against its own author.

**What waits, deliberately:**

- **Code adapter bursts** — behind the atomic programme's mastery
  sequence (§1's honest inheritance note). The first Code burst is
  chartered here and scheduled by evidence, not enthusiasm.
- **The Modula reader** (milestone, §5) — built after the harness
  qualifies at scale and the privacy enumeration of §5 has been
  reviewed as built, not as written.
- **Any certification claim for code generation** — behind Andrei's
  post-V2 ruling on the exclusion (§6).

---

*Charter recorded 2026-12-30. The domain's first principle is the
one its founder stated the night it was chartered: the compiler
proves validity; only independent evidence proves correctness; and
no one — model or programme — grades their own homework.*
