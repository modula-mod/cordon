# Ed25519 — Independent Cryptographic Review

**Reviewer:** independent review agent (did not write the code under review)
**Date:** 2026-12-30
**Directive (Andrei, 2026-12-30 10:40 GMT):** "Before replacing the deployed
Seal verifier, I'd require an independent cryptographic review, including
malformed signatures, noncanonical encodings, small-order points and
signing-side timing leakage. Passing RFC vectors and matching Python on
ordinary cases is necessary, but not enough for a security-critical
implementation."
**Targets:** `runtime/ed25519.cor`, `runtime/sha512.cor` (branch
`cordon-one/first-useful`, at `a97c912` + this review's commit), and their
use in `tools/seal/seal_engine.cor`, `tools/seal/seal_tool.cor`,
`tools/seal/seal_common.cor`.
**Method:** full source read; the project's own proof suites re-run
(`ED25519: ALL VECTORS PASS`, `SHA512: ALL VECTORS PASS` — necessary, not
sufficient); a purpose-built adversarial battery
(`tests/ed25519_review_battery.cor`, full output in
`tests/ed25519_review_battery.results.txt`) whose verify-case verdicts are
scored against a **strict reference** (libsodium via PyNaCl: canonical
encodings required, small-order public keys rejected) with OpenSSL (Python
`cryptography` 41.0.7) recorded as a second reference; forgery vectors
constructed with an independent pure-Python Ed25519 implementation
(RFC 8032 reference style, cross-checked against OpenSSL); field/scalar
differentials against Python big-int arithmetic.

---

## The acceptance semantics this implementation realises (one paragraph)

`ed25519_verify` (ed25519.cor:627) is the **cofactorless** RFC 8032
equation `[S]B == R + [H(R‖A‖M) mod l]·A`, with `S < l` enforced
(`sc_ge_l`, equality rejected), both encodings required to decompress to a
curve point (a square root must exist; the `x = 0, sign = 1` encoding is
rejected), and the hash taken over the **raw encodings as presented**. It
performs **no canonical-encoding check** — `y` is read mod `p`, so an
encoding of `y + p` (or of `y = p` itself) is accepted as the same point —
and **no small-order screening** of `A` or `R`: any torsion component is
accepted exactly as ZIP-215 prescribes. Its acceptance set is therefore a
strict superset of libsodium's: on the battery it agrees with OpenSSL on
every forgery case (OpenSSL also verifies cofactorlessly without torsion
screening) and diverges from libsodium on 12 of 27 cases. This is a
coherent, standardised semantics (ZIP-215) — but it is **not** the strict
semantics a verifier usually means when it says "Ed25519 verify", and the
difference is exploitable by anyone who can choose the public key a
signature is checked under (see 1.4).

---

## 1. Verification strictness

### 1.1 Malformed signatures — **SOUND**

Battery cases, all REJECT as strict requires: signature truncated to 63
bytes; public key truncated to 31 bytes; one bit flipped in `R`, in `S`,
and in `A`; baseline signature checked against an extended message; `R`
replaced by an encoding with no square root (`invalid-point-R`); `A`
replaced likewise (`invalid-point-A`). Length checks are the first thing
`ed25519_verify` does (ed25519.cor:628), and decompression failure
(`valid: false`) rejects on both points (:630, :636).

### 1.2 The scalar `S` — **SOUND**

`S = l`, `S = l + 1`, `S = 2^256 − 1`, and the classic malleation
`(R, S + l)` of a genuine signature are all rejected. `sc_ge_l`
(ed25519.cor, byte-lexicographic from byte 31) returns true on equality,
so the boundary sits exactly at `S ≥ l` → reject, as required.

### 1.3 Noncanonical encodings — **FINDING** (severity: moderate as a library property; low in the current Seal deployment)

`ge_decompress` (:421) feeds the low 255 bits of the encoding to
`fe_frombytes`; field arithmetic then works mod `p`, and nothing ever
compares the input encoding against the canonical re-encoding of the
recovered point. Consequences, all demonstrated against the compiled
implementation:

- `noncanon-A-identity` — the identity key encoded as `y + p`
  (`ec ff…ff 7f`) verifies the same constructed signature as the canonical
  encoding. DIVERGE-FROM-STRICT.
- `noncanon-R-identity` — `R` = identity encoded as `y + p`, `S = 0`,
  under the canonical identity key: ACCEPT. DIVERGE-FROM-STRICT (OpenSSL
  rejects this one; libsodium rejects it too).
- `noncanon-A-order4` — an order-4 key under its `y + p` encoding:
  ACCEPT. DIVERGE-FROM-STRICT.
- Probe (not in the battery): the encoding of `y = p` exactly
  (`ed ff…ff 7f`) decompresses as VALID — it is silently treated as
  `y = 0`.

For completeness, one canonical-form guard does exist and works: the
identity encoding with the sign bit set (`x = 0, sign = 1`) is rejected
(probe: `SIGNBIT-IDENTITY: REJECT`), matching RFC 8032.

### 1.4 Small-order points — **FINDING** (severity: high as a library property; mitigated in the current Seal deployment — see below)

There is no torsion screening anywhere in the verify path. For **every**
torsion encoding of `A`, a signature was forged without any secret key by
choosing `R = [r]B`, `S = r` and brute-forcing a message whose
`k = H(R‖A‖M) mod l` annihilates `A` (`k·A = identity`); the compiled
implementation ACCEPTS all of them:

| case | A | result |
|---|---|---|
| forge-A-identity | identity (order 1) | ACCEPT |
| forge-A-id-R-id-S0 | identity, with R = identity, S = 0, arbitrary message | ACCEPT |
| forge-A-order2 | (0, −1) | ACCEPT |
| forge-A-order4-a / -b | both order-4 points | ACCEPT |
| forge-A-order8-a / -b / -c / -d | all four order-8 points | ACCEPT |

libsodium rejects every one. OpenSSL (the `cryptography` library) accepts
every one — recorded plainly: on this axis Cordon matches OpenSSL's
semantics, not libsodium's. `forge-A-id-R-id-S0` is the sharpest form:
**any** message "verifies" under the identity key with `R = identity`,
`S = 0`, no key material at all.

**Mitigation in the current deployment.** `seal_engine.cor` never lets a
seal choose its own `A`: the public key comes only from the pinned table
`se_trusted_key`, indexed by `key_id = sha256(pub)`, and an unknown
`key_id` is refused before verification. The pinned issuer key is honestly
generated and lies in the prime-order subgroup, so the torsion forgery
does not reach the deployed engine today. The `R` side alone did not
yield a forgery either (`smallorder-R-honest-A` is rejected — with `A` in
the subgroup and `S < l`, torsion in `R` cannot be compensated without
the secret key). The finding is therefore about the **library**: the day
`ed25519_verify` is reused to check a signature under an externally
supplied key — the natural next step for a growing Seal programme — it
will silently offer ZIP-215 acceptance to callers who believe they have
strict verification.

## 2. Signing side

### 2.1 Determinism — **SOUND**

`ed25519_sign` (:615) implements RFC 8032 exactly: `h = SHA-512(seed)`,
clamp, `r = H(prefix ‖ M) mod l`, `S = (r + H(R‖A‖M)·a) mod l`. The
battery's determinism fixture (fixed seed and message) reproduces the
OpenSSL-generated signature **byte-for-byte**, is identical across
repeated calls, and its output verifies. No RNG is involved anywhere in
signing, so there is no nonce-reuse or bad-randomness surface.

### 2.2 Timing leakage — **FINDING** (severity: structural; exploitable in principle — context below)

- **`ge_scalarmult` (ed25519.cor:455), branch at :461** —
  `if bit == 1 { r = ge_add(r, p) }`: a secret-dependent branch executes a
  full point addition for every set bit of the scalar. This function runs
  on the clamped **secret scalar** and on the **secret nonce** `r` inside
  `ed25519_sign`, and on the secret scalar inside `ed25519_derive_pub`.
  Indicative measurement (shared VPS, noisy — indicative only): 30 ×
  `ge_scalarmult_base(0)` took 0.099 s user time vs 30 ×
  `ge_scalarmult_base(2^256−1)` at 0.176 s — a ~1.8× Hamming-weight signal
  visible even at this crude granularity. Classified
  **exploitable-in-principle**: a timing observer of repeated signings
  learns the nonce's and the clamped scalar's bit pattern statistics.
- **`sc_reduce64` (:493)** — the per-bit conditional subtraction
  (`if ge { rem −= l }`) makes the running time depend on the value being
  reduced. In signing it reduces the secret nonce `r`, the secret product
  `k·a` (via `sc_muladd`), so its timing is data-dependent on secret
  material. Classified **structural** (same class as above, smaller
  signal).
- **`fe_pow` (:350), branch at :356** — reviewed: the branch is on the
  *exponent's* bits, and both exponents used are public constants
  (`p − 2`, `(p + 3)/8`). **Absent** for secret data.
- **`ed_bytes_eq` (:35)** — early-exit comparison, but every call site
  compares public values (encodings in verify; public keys in
  `seal_tool`). **Absent** for secrets.
- **Language level** — Cordon compiles to C++ with no constant-time
  construct or guarantee; whether the compiled binary preserves even a
  hypothetical source-level constant-time property is
  **NOT-TESTABLE-HERE** (no instruction-level audit of generated code was
  performed). The source-level findings above stand regardless of
  compilation.

Context, stated fairly: the Seal signer is an offline, operator-run tool
reading a root-only key; there is no online signing oracle and no
co-located tenant in the current design, so this finding does not endanger
the deployed system as it stands. It must be recorded as a known
limitation, and it becomes a real exposure if signing ever moves online
or onto a shared host.

## 3. Field and scalar arithmetic — **SOUND**

- **The `fe_mul` fix is correct.** The alternating-radix subtlety is real:
  `bitpos(i) + bitpos(j) = bitpos(i+j) + 1` iff both indices are odd, and
  the conditional doubling at the convolution site (comment in `fe_mul`,
  :225) accounts for exactly that — this is ref10's pre-doubled odd limbs,
  made explicit. Its neighbours were audited: the wrap of positions ≥ 10
  by `×19` matches `2^255 ≡ 19 (mod p)`, and `fe_sq` correctly routes
  through `fe_mul`.
- **Overflow bounds.** After `fe_reduce`, limbs are `< 2^26`; convolution
  terms are `< 2^52` (×2 for odd×odd `< 2^53`), ten-term sums `< 2^56`,
  wrap terms `19·c < 2^61` — no i64 overflow path in `fe_mul`. `fe_carry`'s
  three passes suffice for these bounds, and its handling of negative
  limbs (from `fe_sub` results) is value-preserving: each carry step
  preserves the represented integer, and the top-limb wrap multiplies by
  `19 ≡ 2^255 (mod p)`.
- **Differential evidence.** 71 field cases (`mul`/`add`/`sub`/`neg`/
  `invert`, including negative intermediates, max-limb operands
  `p − 1`, `p − 2`, `2^254`, and the constant `d`), 13 `sc_reduce64` cases
  (including `2^512 − 1`, `l`, `l − 1`, `2^511`), and 8 `sc_muladd` cases
  (including `a = b = c = l − 1` and `a = b = c = 2^256 − 1`) — **all
  byte-equal** to Python big-int results. Every battery verification
  additionally exercises thousands of `ge_add`/`ge_double` operations
  against independently constructed vectors.
- **Recorded convention:** `fe_invert(0) = 0` (i.e. `0^(p−2)`), the usual
  ref10 convention. It is unreachable as a division-by-zero in
  `ge_decompress`: `v = d·y² + 1 = 0` would require `y² = −1/d`, and
  `−1/d` is a non-residue mod `p` (since `−1` is a residue and `d` is
  not), so `v` is never zero for any encoding.

## 4. SHA-512 — **SOUND** (within its stated bound)

22 message lengths — 0, 1, 3, the padding boundaries 55/56/57, 63/64/65,
111/112/113, 119/120, block edges 127/128/129, 191/192, 255/256, 1000 —
all byte-equal to `hashlib.sha512`. The split-word (2 × i64) arithmetic
is exact for every operation used; the rotations and shifts are only ever
called with the FIPS constants, all of which the implementation handles
(including the `n = 32` swap and `n > 32` recursion paths). **Stated
bound, recorded:** the 128-bit length field's high word is written as
zero and the bit length is an i64, so messages of ≥ 2^61 bytes would be
length-encoded incorrectly. The bound is declared in the file header,
is unreachable for Seal bodies (kilobytes), and hashing 2^61 bytes to
test the boundary is **NOT-TESTABLE-HERE**. Verdict: SOUND within the
declared bound.

## 5. Key handling in the Seal tools — **SOUND** (one low observation)

- **No private key material exists in the repository.** Grep evidence:
  the only occurrences of the key's filename are documentation, the
  tool's path constant, and the negative suite's logs recording that
  reading it is DENIED. No PEM block, seed, or derived scalar is
  committed anywhere in the tree.
- **`load_issuer_key` (seal_common.cor:396) fails closed:** it refuses a
  missing file, refuses any file whose mode carries group/other
  permission bits, refuses anything that is not a 48-byte Ed25519
  PKCS#8 DER with the exact expected prefix, and only then extracts the
  32-byte seed. The seed flows to exactly two call sites —
  `ed25519_derive_pub` and `ed25519_sign` (seal_tool.cor:108, :164) —
  and is never printed, logged, or written.
- **The verifying process cannot reach the key.** `seal_engine.cor`
  contains no seed handling and no key-loading code at all; its trust
  root is the pinned public key table. Every failure path in the engine
  terminates in REFUSE (exit 3) — missing signature, wrong algorithm,
  revoked key, unpinned key, unreadable registry, tampered body,
  manifest mismatch, quarantined or non-canonical lineage. Fail-closed
  throughout; corroborated by the Phase A differential record
  (`tools/seal/seal_diff_fixtures.md`, 32/32) and the negative suite log
  (`tools/seal/evidence/v2-negative-suite-cordon.log`, 13/13, positive
  control SERVEs).
- **Low observation (not a crypto finding):** the permission check reads
  the mode via a `stat`-through-temp-file helper (`sc_file_mode`), and
  check-then-read on a path is inherently racy. For an offline,
  root-operated tool this is standard and acceptable; it is recorded so
  the replacement decision is made with it in view.

---

## Battery summary

`tests/ed25519_review_battery.cor` (results:
`tests/ed25519_review_battery.results.txt`), exit code 1 — findings
present:

- Verify cases: 27 — 15 match strict semantics, **12 DIVERGE-FROM-STRICT**
  (9 torsion-`A` forgeries incl. the trivial identity forgery; 3
  noncanonical-encoding acceptances).
- Arithmetic differentials: **117 / 117 PASS** (field 71, `sc_reduce64`
  13, `sc_muladd` 8, SHA-512 22, signing determinism 3).

## Recommendation

**NOT FIT to replace the deployed Seal verifier as a like-for-like strict
verifier today.** The arithmetic core (§3), SHA-512 (§4), signing
determinism (§2.1) and key handling (§5) need no changes — the blocker is
verification semantics (§1.3, §1.4), and it is a blocker precisely because
the replacement would be silent: every existing seal still verifies, and
the widened acceptance would only become visible the first time the
verifier is pointed at an attacker-influenced key.

Either of two paths makes it fit:

- **(a) Harden to strict semantics.** In `ge_decompress`/`ed25519_verify`:
  reject noncanonical encodings (require the encoding to equal the
  canonical re-encoding of the recovered point, equivalently `y < p` with
  sign consistency), and screen `A` and `R` for small order (a subgroup
  check `[l]P == identity` for both points is the direct form). The
  acceptance test already exists: this battery must run divergence-free,
  and it should then be wired into the project's suite so the semantics
  cannot silently widen again.
- **(b) Adopt ZIP-215 explicitly.** A recorded decision by Andrei that the
  Seal verifier's semantics *are* ZIP-215-class (cofactorless, torsion
  components accepted, noncanonical encodings accepted), with the threat
  model written down: keys are honestly generated and pinned in the
  engine, and signatures are never accepted under externally supplied
  keys. Under that recorded decision the implementation as-is is a
  correct realisation of the chosen semantics.

The signing-side timing findings (§2.2) do not block replacement of the
*verifier*; they are recorded as a known limitation of the *signer*,
acceptable for offline operator use, and must be revisited before any
online or shared-host signing.

---

## Outcome addendum (2026-12-30)

Andrei's decision on the two paths above was **"Both"**: path (a)
was executed, and path (b)'s formal record was made — as a recorded
decision *against* ZIP-215 semantics for Seal. The hardening landed
on `cordon-one/first-useful`: `ed25519_verify` now rejects
noncanonical encodings (`y < p` required, the `x == 0 / sign == 1`
guard kept) and screens both `A` and `R` to non-identity members
of the prime-order subgroup (`[l]P == identity` subgroup check
plus small-order rejection). This battery now runs
divergence-free (27/27 MATCH — the 12 divergences recorded above
all reject, every valid case still accepts; 117/117 arithmetic
differentials green) and is wired into `tests/run_tests.sh` as a
standing acceptance test. The decision, the threat model, and the
standing signing-side timing constraint are recorded in
`docs/v1/ED25519-SEMANTICS-DECISION.md`. The deployed Seal
verifier was **not** switched by this work; replacement remains a
separate governed act for Andrei.
