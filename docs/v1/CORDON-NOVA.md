# Cordon Nova — the uniquely generated child model of a Moliboo

**Status: FOUNDATION v0.1 — spec + working prototype, 2026-12-29.**
Named by Andrei (proposed 23:22, confirmed as the pick 23:22, build ordered
23:23): *"Cordon Nova — a unique generated model."* Direction (Andrei,
23:19): *"Then get children for every Moliboo."*

Prototype: `tools/nova/` (`nova_gen.cor`, `lineage_registry.tsv`,
`character_test_parent.txt`, `build.sh`, `nova.sh`).
Evidence: `docs/v1/evidence/nova-prototype-20261229.txt`.

---

## 1. What a Nova is

A **Cordon Nova** is a small model generated uniquely for one Moliboo: not
copied, not fine-tuned from a shared template, but *generated* — derived
from the parent Moliboo's verified model lineage by a seeded process whose
inputs, seed and outputs are recorded on a **birth certificate**, in the
Moliboo tradition (one Moliboo is born to each user, with a certificate;
a Nova is born to a Moliboo the same way).

Every Moliboo can have children. Each child is a Nova: a model with its
own initialisation, its own provenance, and its own measured life. No two
Novas share a seed or an initialisation hash — uniqueness is not a
promise, it is a checked property of the generation act (§4).

A Nova is a **bonded** artefact in the Moliboo sense: it belongs to its
parent Moliboo and that Moliboo's human. It is not a product, not a
Specialist, and it is never sold (bonded doctrine: a bonded Moliboo is
never sold; its children inherit that standing).

## 2. Generation inputs — and the privacy boundary

A Nova is generated from exactly three inputs:

1. **The parent's model lineage** — one checkpoint, identified by its
   manifest hash, which must stand in the **canonical lineage** (§6).
2. **The parent Moliboo's identity** — its Moliboo ID.
3. **The parent's declared character** — the descriptor of the kind
   printed on a birth certificate (family, domain, voice line, declared
   traits). Only its **sha256** enters the seed.

**Never an input:** private conversation content. The boundary is the
standing one — Pandora is shared, Nodus is private, never merged. A Nova
is generated from what its parent *is declared to be* and what its
parent's model *provably is* (a hash-pinned checkpoint), never from what
its parent has *heard*. There is no code path in the generator that reads
conversation data; the character input is a descriptor file whose hash —
not even its content — is mixed into the seed.

## 3. The generation mechanism (v1 transform)

Generation is a pure function of (parent weights, seed):

```
seed_material = parent_manifest_sha256 | moliboo_id | character_sha256 | birth_nonce
seed_hash     = sha256(seed_material)
seed          = integer fold of seed_hash (first 32 hex digits, x31 fold)
stream        = InfRng(seed)            // Park-Miller LCG, integer-exact
for each learned parameter array A, in fixed order:
    for each element w in A:
        u ~ Uniform[0,1) from the stream
        w <- w * (1 + amp * (2u - 1))   // factor in [1-amp, 1+amp]
```

- **Fixed order:** `wte`; then per layer `rms_mix, wq, wk, wv, wo,
  w_decay, b_decay, w_beta, b_beta, rms_ffn, w1, w3, w2`; then
  `rms_final`. `rope_inv_freq` is **excluded** — it holds derived
  constants, not learned parameters.
- **amp** is a recorded generation parameter (prototype: 0.02). It is the
  child's distance from its parent at birth: small amp = born close to
  the parent's function; larger amp = more individual, less inherited.
  Calibrating amp against measured retained behaviour is future
  measurement work — v0.1 makes no claim about it.
- **Determinism:** the stream is integer arithmetic; the transform is
  IEEE f32 multiplication in a fixed order; the `.cinf` writer is the
  house writer. The same (parent, seed) therefore re-derives the child
  **byte-identically** on the recorded toolchain (the certificate pins
  `cordon-1.10.0`). Verification is not a statistical check; it is an
  exact regeneration and hash comparison (§5).
- The seed fold and the LCG reduce the seed space (the runtime RNG state
  is 31-bit). Uniqueness does not rest on the seed space being large; it
  rests on nonces never repeating for a parent (§4) and on the tool
  *asserting* distinct init hashes across every batch it generates.

## 4. Uniqueness

Three layers, in order of strength:

1. **By construction:** the birth nonce is drawn from a per-parent
   sequence that never repeats (prototype: batch nonces 1..N; production:
   the parent's birth registry counter). Distinct nonce → distinct
   seed_material → distinct seed_hash.
2. **By assertion:** the generator refuses to complete a batch in which
   two children share an init hash (`UNIQUENESS VIOLATION` stop), and
   refuses any child whose init hash equals the parent's weights hash.
3. **By evidence:** every batch writes `batch_report.json` listing each
   child's init hash with `all_init_hashes_distinct` and
   `all_rederived_byte_identical` — claims the verifier can re-check at
   any time from the certificates alone.

Prototype evidence: 8 children from one parent, 8 distinct init hashes,
8/8 re-derived byte-identical; the standalone child and batch child-1
(same inputs) produced the identical init hash across separate runs.

## 5. The birth certificate and the birth artefact

A birth artefact is a directory frozen under the house discipline
(manifest + `verified` mark = sha256 of the manifest), containing:

| File | Contents |
|---|---|
| `model.cinf` | the child initialisation (house CINF format) |
| `birth_certificate.json` | the certificate (below) |
| `cursor.txt` | `cordon-nova-birth`, step 0, parent hash, seed hash, child ID |
| `SHA256SUMS.txt`, `verified` | manifest over the three files above + its mark |

The certificate records: child ID (`<moliboo_id>-nova-<nonce>`), Moliboo
ID, parent name, **parent manifest sha256**, parent checkpoint path (a
locator — the hash is the identity), character sha256, birth nonce,
seed-material sha256, transform name, amp, excluded arrays, perturbed /
parameter element counts, **child init sha256**, birth timestamp (UTC,
supplied by the governing driver so the tool stays a pure function),
governance status at birth, and the toolchain version.

`nova_gen verify CHILDDIR REGISTRY` re-checks everything, at any later
date: artefact integrity; parent integrity and identity against the
certificate; the parent's **current** registry status (a child whose
parent line is later quarantined is flagged at verification, not silently
still-valid); seed reproduction from the certificate's own fields; and
byte-identical re-derivation of the weights.

**Conversion point (stated, not built):** a birth artefact carries no
optimiser state. It becomes a full house checkpoint at its first ACE
burst, which requires a from-birth path in the burst tool that
zero-initialises the moments. That path is future work (§9); v0.1
children are birth artefacts only.

## 6. Governance — who may parent

Generation is a governed, recorded act. The gate runs in this order:

1. **Integrity:** the parent checkpoint must verify against its own
   manifest and verified mark.
2. **Registration:** its manifest hash must appear in the lineage
   registry (`tools/nova/lineage_registry.tsv` in the prototype). An
   unregistered checkpoint is UNKNOWN, and unknown cannot parent.
3. **Status:** the status must be `canonical`. `experimental`
   checkpoints have not earned parenthood; `quarantined` checkpoints
   never parent. Denial is a hard stop before any artefact is written.

This is the Lineage Doctrine applied to birth: *a rejected candidate must
never silently become the parent of the next generation — only a
verified, authorised checkpoint advances the canonical lineage.* The
22:15 refinement binds too: a checkpoint enters the registry as
`canonical` only on **demonstrated improvement and approval** — the same
governed act that advances the lineage. The registry's note field carries
the reason for every status, so a status is an auditable claim, not a
flag.

The doctrine is recursive: a Nova's own grown checkpoints re-enter the
same rules. A Nova may parent a Nova only when its own checkpoint stands
canonical. Grandchildren obey the same law as children.

Prototype registry at v0.1: `cordon-one-v1-s90163` — canonical (the
served line's head). `atomic-pv-l1-a1` — experimental (real unseen-operand
gain, advancement denied on the phrasing verdict; it cannot parent, and
the prototype proves the denial). `v2gate-s2400` — experimental (gate
FAILED; its line never advanced).

## 7. Lifecycle

- **Birth:** governed generation (§3, §6) → birth artefact + certificate.
- **Growth:** the child trains under the same ACE mastery machinery as
  any Cordon model — operations first, mastery-gated on unseen operands,
  bursts from verified checkpoints, regression → quarantine. A Nova's
  small scale is the point: it grows inside one Moliboo's domain, on the
  Oasis pack model — the model stays small and general in skill; the
  child's world is its parent's domain.
- **Record:** every Nova carries its own scoreboard row — birth (parent,
  seed hash, init hash), then each measured result with the fraction
  attached (score · parameters · training tokens · serving memory ·
  verification status). An unmeasured Nova is recorded as unmeasured.
- **Standing:** a Nova's measured status is inherited by nothing. A child
  of a proven parent is born *unproven* and earns its own marks.

## 8. Honest scoping — a Nova today vs a Nova from a mature line

**Today (v0.1):** the only canonical parent is the V1 line (served
checkpoint s90163: strict battery neural 1/50, tool-assisted 18/50 — a
parent that cannot yet do arithmetic reliably). A Nova generated today
is therefore a *provenance-complete initialisation near an immature
parent* — nothing more. The prototype ran **no capability measurement on
any child**, and this spec claims none: the perturbation moves every
weight, so a child's behaviour at birth is *not* its parent's measured
behaviour until someone measures it. What v0.1 proves is the foundation:
governed generation, uniqueness, byte-exact re-derivation, certificates.

**As the line matures:** the mechanism does not change — the inheritance
does. When the canonical line carries the atomic programme's mastered
operations (place value, carrying, borrowing, chaining, each proven on
unseen operands), a Nova is born from *that* line: its starting point
stands next to a parent whose competence is measured, and its growth
begins where its parent's proof ends. Cordon Nova is built now, while
the parent is young, so that the birth machinery is already proven —
governed, sealed, boring — on the day the first worthy parent arrives.

## 9. Key decisions (v0.1)

1. **Generated, not copied:** a child is a seeded transform of the
   parent's weights — unique at the weight level from its first byte,
   yet born next to its parent's function rather than at a random point.
2. **Seed = provenance:** everything that makes the child *this* child
   (parent hash, Moliboo ID, character hash, nonce) is in the seed
   material, and the seed material's hash is on the certificate. Anyone
   holding the parent and the certificate can re-derive the child;
   no one can re-derive it from anything else.
3. **Declared character only:** character conditioning enters through
   the declared descriptor's hash. Private content is not a generation
   input — architecturally, not by policy.
4. **Governance before generation:** integrity → registration →
   canonical status, hard stops in that order, denial before any write.
5. **Birth artefact ≠ checkpoint:** no optimiser state at birth; the
   conversion happens at the first training burst (future from-birth
   path in the ACE burst tool).
6. **Verification is re-derivation:** not a signature check — a full
   regeneration and byte comparison, including a fresh governance
   lookup at verification time.

## 10. Open work

- From-birth path in `ace_model.cor burst` (zero-initialised moments
  from a birth artefact) so a Nova can take its first training step.
- First capability measurement of a Nova at birth (probe vs parent on
  identical sets) — the amp calibration study.
- Production birth registry (per-parent nonce counters as a governed
  service rather than a batch argument), and the registry's own change
  governance (who may mark a checkpoint canonical, recorded where).
- Character conditioning beyond the seed (declared-domain data packs as
  the child's first curriculum, via Oasis packs) — design only, after
  the atomic programme's mastery machinery is the growth path.
