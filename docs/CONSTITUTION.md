# The Native Intelligence Constitution — CORDON-MISSION-02

Status: vertical slice IMPLEMENTED and proven (2026-12-26).
Source: `core/` (contracts, ledger, nodus, aki, gaia, governor,
mar, child, bus, budget, genome, lab, interop) with two proof
fixtures: `tools/cycle.cor` (34 checks) and `tools/integrity.cor`
(40 checks), both wired into the conformance suite.

## The design rule

**No intelligence component may grant itself authority because it
successfully reasons or learns.** AKI and the Governor live inside
the Cordon ecosystem but outside GAIA's authority. Authority flows
only through typed, signed, expiring artefacts — an AKI Verdict, a
Governor Decision, a MAR Receipt — and every institution checks
the artefacts of the others before acting.

## The four layers (Andrei, 2026-12-26)

1. **Cordon Language & Compiler** — direct machine-code generation
   (mandatory milestone; today the compiler emits C++ — ADR-004
   blocker 2), native tensors and differentiation, static shape
   checking, memory ownership, typed permissions, reproducible
   builds.
2. **Cordon Intelligence Engine** — model creation, training,
   inference, distillation; dynamic experts and generated
   parameter blocks; reasoning, planning, tool execution (MAR
   executes here, on Layer-3 authority); adaptive computation;
   lifelong learning.
3. **Cordon Knowledge & Evolution** — Nodus retrieval and memory,
   parameter virtualisation and chunk loading, essence
   compression, GAIA/AKI/Governor as independent native
   components, signed lineage, immutable evaluation, rollback.
4. **Cordon Ecosystem** — the Moliboo parent–child inheritance
   protocol, the distributed specialist network, the native
   registry, developer tooling, local-first deployment.

The six institutions live in Layer 3 (with MAR's execution arm in
Layer 2). The ESSENCE-20T programme builds on this foundation.

## The six institutions

| Institution | Authority | May never |
|---|---|---|
| GAIA Core (`core/gaia.cor`) | propose claims + actions, with cited evidence and declared uncertainty | promote, approve, execute — its module contains no such call (suite-enforced) |
| AKI Core (`core/aki.cor`) | judge: VERIFIED / REJECTED / INSUFFICIENT_EVIDENCE / QUARANTINED / UNKNOWN | propose, promote, execute |
| AGI Governor (`core/governor.cor`) | decide: signed, expiring Decisions from AKI evidence + presented Authority; conflict resolution; revocation | be rewritten by an agent (policy changes need human-level authority) |
| Nodus Core (`core/nodus.cor`) | keep knowledge: observation / hypothesis / canonical / contested / quarantined / superseded, revisioned, provenance-bound | canonicalise without a VERIFIED verdict + approved decision |
| MAR (`core/mar.cor`) | execute authorised actions exactly once, within budget, and issue Receipts | execute on a denial, a forged/expired/revoked decision, a replay, or beyond budget |
| Ledger (`core/ledger.cor`) | remember: append-only, hash-chained, HMAC-authenticated history | be rewritten — verification detects tampering |

## Typed contracts (`core/contracts.cor`)

Knowledge, Observation, Claim, Evidence, Verdict · Proposal,
Policy, Capability (as Authority levels), Budget, Decision ·
Action, Receipt, ModelArtifact, Lineage · MemoryScope, Identity,
IntelligenceRequest — plus the Extension's Message (bus), OpBudget,
Genome, Lab and InterfaceManifest.

## The Extension (Intelligence Integrity)

- **Intelligence Bus** (`core/bus.cor`): typed messages carrying
  actor, purpose, correlation id and authority context; the bus
  itself refuses role violations (GAIA cannot send a DECISION).
- **Compartments**: separate stores, separate keys, role-checked
  sending — sharing a language is not sharing authority.
- **Doubt**: AKI distinguishes REJECTED (evidence disproves),
  INSUFFICIENT_EVIDENCE (no evidence), UNKNOWN (evidence kind not
  evaluable) and QUARANTINED (contradiction).
- **Conflicts**: contested records coexist with provenance;
  resolution is a human Governor act; the loser is superseded,
  never deleted.
- **Budgets**: every operation charges compute/requests/memory
  against an OpBudget before running.
- **Recovery**: institutions are file-backed; reopening recovers
  head, sequence and knowledge; revocation invalidates pending
  actions immediately.
- **Genome** (`core/genome.cor`): hash-bound inherited profiles;
  children are issued from a certified genome and keep their own
  identity, store and evolution.
- **Laboratory** (`core/lab.cor`): candidates live in a sandbox;
  the certified store is unreachable through the lab; promotion
  judgement is Pareto per domain.
- **Interop** (`core/interop.cor`): versioned manifests; identity
  + major version must match.
- **Adversarial proofs**: forged decisions, corrupted artifacts,
  resource storms, replay, staleness, cross-child isolation — all
  in `tools/integrity.cor`.

## Proposed language constructs (NOT current syntax)

Andrei's proposed first-class declarations — `knowledge`,
`memory`, `capability`, `budget`, `proof`, `policy`, `lifecycle`
(alongside the existing `model`/`train`/`lifecycle`) — are
recorded here as proposals. Today the institutions are a Cordon
*library* with enforced contracts; promoting them to grammar is
future language work, and nothing in this document claims
otherwise.

## Honest limitations of the slice

- Institutions are in-process Cordon modules with file-backed
  stores, not networked services; the bus is inbox files with
  role enforcement, not a transport protocol.
- Signatures are HMAC (symmetric): verifiers hold the shared key.
  Asymmetric signatures (Ed25519) remain the recorded step for
  independent verification, as in govern v3.
- Nodus enforces typed-artefact presence and status rules;
  decision-signature verification lives with the Governor's key
  holders (Governor, MAR). A public-key countersignature Nodus
  can verify alone arrives with asymmetric signatures.
- "Semantic indexing" in this slice is subject/predicate
  indexing; embedding-based retrieval is Nodus research work
  (ESSENCE-20T track 3), not present here.
- The fixtures are deterministic and small by design: they prove
  the authority mechanics, not scale.
