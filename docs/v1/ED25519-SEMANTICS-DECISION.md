# Ed25519 verification semantics — decision record

**Decided by Andrei, 2026-12-30.** In reply to the independent
cryptographic review (`docs/v1/ED25519-REVIEW.md`, commit `cb181fa`),
which found the native port `runtime/ed25519.cor` NOT FIT to replace
the deployed Seal verifier and offered two paths to fit — (a) harden
to strict semantics, or (b) formally adopt ZIP-215 semantics with the
threat model written down — Andrei's decision was: **"Both."** Harden
the verifier, *and* record the semantics decision and threat model
formally. This document is that record; the hardening is the
accompanying change to `runtime/ed25519.cor`.

---

## The decision

**Strict acceptance semantics are adopted for Seal artefact
authorisation.** `ed25519_verify` accepts a signature only if all of
the following hold:

- the classic RFC 8032 equation `[S]B == R + [H(R‖A‖M) mod l]·A`,
  with `S < l` enforced;
- both encodings (public key `A`, commitment `R`) are **canonical** —
  the encoded `y` satisfies `y < p`, so an encoding of `y == p`
  exactly, and every `y + p` alias of a genuine point, is rejected
  (the pre-existing `x == 0, sign == 1` decompression guard is kept);
- both points are **non-identity members of the prime-order
  subgroup**: no torsion component (checked directly as
  `[l]P == identity`) and not themselves small-order
  (`[8]P == identity` rejects the eight torsion points, identity
  included).

**ZIP-215-class acceptance was found in the port, considered, and is
rejected for artefact authorisation.** The port as reviewed realised
the cofactorless equation with no canonical-encoding check and no
small-order screening — a coherent, standardised semantics, but the
wrong one here. The reason, in the terms of the decision: Seal's
verifier exists to *refuse* — its verdict is the boundary between an
artefact that serves and one that does not — and its safety may not
rest on a usage discipline. Under ZIP-215 the deployment was safe
only because the engine happens to take `A` from its pinned key
table; the first reuse of `ed25519_verify` under an externally
supplied key would have silently inherited keyless forgeries (the
review constructed them: for a small-order `A`, up to and including
`A = identity, R = identity, S = 0` verifying any message). A
security property that holds by convention instead of by
construction is not a property of the verifier, and Seal does not
accept it.

## Threat model

- **Keys are honestly generated and pinned.** The Seal engine takes
  its verification key only from the pinned key table in
  `tools/seal/seal_engine.cor`; the issuer private key is held
  offline by the operator and is never present in, readable by, or
  reachable from any verifying process.
- **Everything else is adversary-controlled.** Signature bytes,
  encodings, artefact bodies, and — in any future reuse of the
  library — public keys must all be treated as attacker-supplied.
  Verification under externally supplied keys is **out of scope
  unless the strict checks above hold**; after this hardening they
  hold by construction, so the library's acceptance set no longer
  depends on who supplied the key.
- **The verifier's failure mode is refusal.** Every malformed,
  noncanonical, small-order, or otherwise unverifiable input
  terminates in rejection (engine verdict REFUSE, exit 3). There is
  no degraded or partial-acceptance mode.

## Outcome of the hardening (evidence)

- The review battery (`tests/ed25519_review_battery.cor`) is the
  acceptance test and now runs **divergence-free**: 27/27 verify
  cases match the strict reference. The 12 former divergences —
  nine small-order `A` forgeries (including `A = identity,
  R = identity, S = 0`) and three noncanonical-encoding acceptances
  (`y + p` encodings of `A` and of `R`) — all reject; every
  legitimately valid case still accepts.
- No regressions: the 117/117 arithmetic differentials stay green;
  the Ed25519 and SHA-512 proof suites pass; the Seal negative
  suite, run with an engine built on the hardened library, stays
  **13/13** — and its positive controls prove by execution, not
  assertion, that real seals under the pinned (honestly generated,
  prime-order) key still SERVE.
- The battery is wired into the project suite
  (`tests/run_tests.sh`) as a standing acceptance test, so the
  strict semantics cannot silently widen again.

## Standing constraint — signing-side timing

The review's signing-side finding stands and is recorded here as a
constraint, not fixed by this decision: `ge_scalarmult`
(`runtime/ed25519.cor`) executes a secret-dependent point addition
per set scalar bit, on both the clamped secret and the nonce, and
`sc_reduce64`'s conditional subtraction is likewise data-dependent
on secret material (indicative measurement in the review: a
~1.8× Hamming-weight timing signal). This is **acceptable for the
offline, operator-run signer only**. Online or shared-host signing
with this implementation is **prohibited** until a constant-time
implementation exists and has itself passed independent review.

## Boundary of this decision

This decision hardens the in-tree Cordon implementation and its
evidence. It does **not** switch the deployed Seal verifier: the
deployed path keeps its current implementation, and replacing it
remains a separate governed act for Andrei, to be taken with this
record and the review in view.
