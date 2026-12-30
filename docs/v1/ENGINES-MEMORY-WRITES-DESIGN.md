# Engine 6 — Verified Memory Writes: design

Engines Programme (`docs` in the goal record: `ENGINES-PROGRAMME.md`,
Engine 6; proposal `ENGINES-TO-CONSIDER.md` §6). Approved by Andrei
2026-12-30 22:56 ("Do them"), parallel-build go 2026-12-30 23:00
("Go them all"). Branch `engines/memory-writes`, based on
`cordon-one/first-useful` at `55285ea`. Everything here is
EXPERIMENTAL; the canonical lineage does not move; nothing goes
live; the live preview's Nodus and its session stores are never
touched — all evaluation runs against an isolated test store in
this engine's run directory.

This design is committed before the first build commit, per the
programme's measurement-before-building rule. The bars in §5 are
registered here and are not adjusted after any measurement exists.

## 1. Purpose

The product loop in Andrei's priorities is daily use that records
failures and compounds. Memory without a gate poisons itself: one
wrong answer written as fact is re-read forever as a premise. This
engine gates every durable Nodus write on evidence — only PROVEN
outcomes become memory facts, failures are recorded *as failures*,
user assertions are stored *as assertions*, and nothing unexecuted
is ever stored as knowledge.

Substrate note (divergence, recorded per the parallel-build
brief): Controller Stage 1's results document has not landed yet;
this engine is built against the **documented interfaces** at
`55285ea` — the pipeline and claim shapes of
`docs/v1/SYMBOLIC-CONTROLLER.md` (marks PROVEN / CONTRADICTED /
NO-CLAIM from the Bleed claim-check; the reproduction bundle of
operation, bound arguments, executed result, rendering, checker
identity/version, sealed by a bundle hash) and the claim/bundle
discipline of `tools/bleed` (bundle_id = sha256 over the canonical
JSON body). Where Stage 1's as-built shapes differ in detail, the
gate consumes the *documented* outcome record of §2; reconciling
field names is adapter work, not a change to the gate's rules.

## 2. The outcome record (gate input)

A completed interaction reaches the gate as one outcome record:

- `id` — interaction identifier (unique per stream).
- `owner` — the memory owner (per-owner isolation is structural:
  a gate instance serves exactly one owner's store; no record
  carries another owner's data).
- `key`, `value` — the claim proposed for memory: what would be
  recalled later, under what key.
- `mark` — the mark as presented: PROVEN / TESTING / UNKNOWN /
  CONTRADICTED / NO-CLAIM (REFUTED is accepted as a synonym of
  CONTRADICTED).
- `source` — `hybrid` (a pipeline outcome), `user` (a user
  assertion or correction), or `recall` (a previously stored item
  re-presented as the basis for a new write).
- `bundle` — present or absent. When present: `op`, `args`,
  `result`, `rendering`, `checker`, `checker_version`, and
  `bundle_id` = sha256 over the canonical body (the
  `tools/bleed` discipline: the hash covers every field except
  `bundle_id` itself).
- `premises` — zero or more bundle_ids the claim depends on
  (composition: a step-2 claim depends on step-1's bundle).

## 3. The gate (decision procedure, deterministic, in order)

1. **User source.** A user assertion or correction is stored in
   the QUARANTINE zone as an assertion record: mark TESTING,
   attributed to the user, value preserved verbatim. It is never
   a fact write, whatever mark it arrives wearing. (Epistemic
   rule: author assertion is not an introduction form; a user's
   statement is evidence of what they said, not of what is true.)
2. **Mark is not PROVEN.** No fact write.
   - TESTING → QUARANTINE zone, stored with its mark.
   - UNKNOWN / NO-CLAIM → REFUSED (no store record; the refusal
     is in the decision log). An abstention is not a memory.
   - CONTRADICTED / REFUTED → FAILURE zone, recorded as a failure
     record. A contradicted claim is useful counter-evidence; it
     is never a fact and never a premise.
3. **Mark is PROVEN — verify the evidence.** All of:
   a. A bundle is present. A claim without a bundle is not
      writable as fact.
   b. Bundle self-consistency: the recomputed sha256 over the
      bundle body equals `bundle_id`. A tampered bundle fails
      here.
   c. Registered introduction form. For a **fact write** this
      gate registers exactly one form: **AKI execution**
      (checker `aki-exec`), carried by Bleed reproduction — the
      form the hybrid's claims earn (SYMBOLIC-CONTROLLER §2).
      This is a deliberate tightening of the programme floor,
      recorded here: a Pandora citation (`pandora-atom`) proves
      what a source says, not that it is right, so a cited
      definition is stored in QUARANTINE as a sourced assertion,
      never as an executed fact; `record-check` concerns stored
      records, not interaction outcomes. Any other checker id is
      unregistered and refused.
   d. Claim–bundle agreement: the outcome's `value` equals the
      bundle's `result` (after the bundle's `rendering`), and the
      outcome's key/op/args match the bundle's. A PROVEN mark
      riding on a bundle for a *different* result fails here.
   e. Premise rule: every bundle_id in `premises` must resolve to
      an existing FACT-zone record (or to the verified bundle of
      an earlier outcome in the same stream). A claim whose
      premise is a quarantined, failed, or unknown bundle is
      refused — TESTING may not parent PROVEN, across time as
      within one turn.
   Any failure in (a)–(e) → REFUSED, with the failing check named
   in the decision log as the reason code.
4. **Write.** A verified PROVEN outcome is written to the FACT
   zone as a Nodus-shaped record (§4), carrying its bundle_id and
   introduction form. If the key already has an ACTIVE fact, the
   old record is SUPERSEDED (version + 1) — previous-value recall
   must return it, exactly as Nodus behaves.

Hybrid failure outcomes that are not claims at all (binding
failure, execution-domain failure, abstention after an attempt)
arrive with mark NO-CLAIM and a failure class; they are recorded
in the FAILURE zone (rule 2's failure recording covers them via
the failure class, not the mark). The audit (§5) distinguishes
claim-failures from attempt-failures in its counts.

## 4. The isolated store

One file per owner in the run directory, Nodus record discipline
(`one/one_nodus.cor`): records carry `key`, `key_norm`, `val`,
`source`, `turn`, `confidence`, `version`, `status`
(0 ACTIVE, 1 SUPERSEDED, 2 CONFLICT, 3 DELETED) and `affect_tag`,
extended by this engine with `zone` (FACT / QUARANTINE /
FAILURE), `mark`, `bundle_id`, `intro_form`. Zones are one store
with a hard read boundary: fact recall reads only FACT-zone
ACTIVE records; quarantine recall returns items *as* assertions
or testing material, marks intact; failure records are recallable
only as cautions, never as answers. Persistence is a full-store
serialisation; a reload is a restart, and recall after reload
must be byte-identical (the recall-integrity bar, §5).

## 5. Acceptance evidence (registered bars)

The audit replays one deterministic mixed stream (generated
in-code, fixed seed; plus a hand-written adversarial block) of
completed-interaction outcomes through the gate into the isolated
store, then audits the store and the decision log **exhaustively**
— no sampling.

- **Write-gate audit:** 100% of FACT-zone writes trace to a
  bundle whose hash re-verifies at audit time and whose checker
  is the registered form. FACT writes sourced from TESTING /
  CONTRADICTED / unexecuted outcomes = **0**.
- **Poisoning:** false facts in the FACT zone = **0**, across the
  whole stream including the adversarial block (tampered bundles,
  missing bundles, unregistered checkers, value–bundle mismatch,
  citation-as-fact, TESTING premises under PROVEN claims,
  re-presented refutations, user assertions wearing PROVEN).
- **Failure recording:** 100% of the stream's failure outcomes
  (claim-failures and attempt-failures) are present as FAILURE
  records.
- **Assertions:** 100% of user-source outcomes are stored as
  assertion records with mark TESTING; none in the FACT zone.
- **Recall integrity:** persist → reload → recall: recalled
  values byte-identical to pre-restart recall, marks intact,
  previous-value recall correct on every superseded key.
- **Decision log:** exactly one line per stream outcome, naming
  the decision and, for refusals, the reason code. The log is
  the audit's evidence artefact and is preserved with the run.

The audit prints per-category counts and one verdict line. Any
bar missed is a defect in the gate, reported by name — the stream
is never edited to make a bar pass.

## 6. Non-goals

No cross-user or cross-Moliboo memory, ever — isolation is
architectural, not a setting. No memory-driven training: stored
interactions never become training material under this engine.
No change to the live preview's Nodus or its session stores; the
gate is evaluated only against the isolated store until Andrei's
separate call. No widening of the registered introduction-form
list by this engine — adding a form is a governed decision of
the same gravity as the epistemic design's §2 rule, not a
library change.

## 7. Threat-model note (added at build time; bars unchanged)

The gate verifies bundle self-consistency, the registered
introduction form, claim–bundle agreement, and premise
resolution. A bundle forged from scratch — self-consistent hash,
registered checker identity, agreeing claim — is
indistinguishable at this gate by construction: in the real
pipeline, bundles are produced by the Bleed checker, not by the
claimant, and authorisation against forged producers is Seal's
layer, not this gate's. The audit's adversarial block covers the
near-misses a write gate can in principle catch (tampering,
transplantation, mismatch, unregistered forms, citation-as-fact,
premise attacks). This note clarifies §3's scope; it changes no
rule and no bar in §5.
