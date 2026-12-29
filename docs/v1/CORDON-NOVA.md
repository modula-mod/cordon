# Cordon Nova — the uniquely generated child model of a Moliboo

**Status: v1.0 — revised spec + working prototype, 2026-12-29.**
Named by Andrei (proposed 23:22, confirmed as the pick 23:22, build ordered
23:23): *"Cordon Nova — a unique generated model."* Direction (Andrei,
23:19): *"Then get children for every Moliboo."*

**Change note (v0.1 → v1.0, Andrei 2026-12-29 23:40 + 23:42).** The v0.1
mechanism — a seeded multiplicative perturbation of *every* learned
parameter of the parent — is **retired** (§4). Andrei's correction:

> *"For Nova, I would preserve the verified parent backbone and give each
> child its own identity, memory and trainable adapters. Randomly
> perturbing every weight risks destroying skills that the parent already
> learned. Uniqueness should come from individual development, not
> arbitrary damage."*

And its consequence, stated by Andrei as a hard requirement: the adapters
are initialised with **zero effective weight changes**, so the newborn
inherits the parent's behaviour *exactly* — identical, not approximately
equal; any divergence is a defect in the init convention, not an
acceptable "adapter effect". Uniqueness at birth is **potential** — the
child's own seeded adapter parameters, distinct and re-derivable, whose
effect is zero until the child's own training develops them.
Individuality is development.

Prototype: `tools/nova/` (`nova_gen.cor`, `lineage_registry.tsv`,
`character_test_parent.txt`, `build.sh`, `nova.sh`).
Evidence: `docs/v1/evidence/nova-v1-prototype-20261229.txt`
(v0 evidence preserved at `docs/v1/evidence/nova-prototype-20261229.txt`).

---

## 1. What a Nova is

A **Cordon Nova** is a small model generated uniquely for one Moliboo. It
is not a copy of its parent and not a damaged variant of it: it is the
parent's **verified backbone, inherited byte-identically**, plus three
things that are the child's own — an **identity**, a **memory**, and a set
of **trainable adapters** (§3). Its individuality develops as its adapters
train on its own experience while the backbone — the parent's verified
skills — stays frozen and intact.

Every Moliboo can have children. Each child is a Nova: its birth is a
governed, recorded act (§9) whose inputs, seed and outputs are written on
a **birth certificate**, in the Moliboo tradition (one Moliboo is born to
each user, with a certificate; a Nova is born to a Moliboo the same way).

A Nova is a **bonded** artefact in the Moliboo sense: it belongs to its
parent Moliboo and that Moliboo's human. It is not a product, not a
Specialist, and it is never sold (bonded doctrine: a bonded Moliboo is
never sold; its children inherit that standing).

## 2. Generation inputs — and the privacy boundary

A Nova is generated from exactly three inputs:

1. **The parent's model lineage** — one checkpoint, identified by its
   manifest hash, which must stand in the **canonical lineage** (§9).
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
not even its content — is mixed into the seed. The child's memory (§7)
begins empty of everything except its genesis record; nothing of the
parent's memory is copied into it.

## 3. The v1 mechanism — preserved backbone, seeded adapters

A child's state at birth is the pair **(backbone, adapters)**:

### 3.1 The backbone — preserved exactly

The child's `model.cinf` is a byte-identical copy of the parent's
`model.cinf`. It is copied, never transformed, rescaled or re-saved; the
generator asserts `sha256(child backbone) == sha256(parent model.cinf)`
at generation, and verification re-checks it against both the certificate
and the parent's live weights. **No learned parameter of the parent is
altered, anywhere, for any reason.** The parent's verified skills are the
child's inheritance, intact by construction.

### 3.2 The adapters — the child's only unique parameters

Each child carries low-rank adapter pairs at two points in **every**
transformer layer: the attention output projection `wo` (out = D,
in = D) and the FFN down-projection `w2` (out = D, in = MLP). At serving
and in training, the effective matrix is `W + B·A`, with the backbone `W`
frozen. Rank **r = 8**.

- **A (input-side factor), r × fan_in** — drawn from the child's seeded
  stream (§5), uniform in (−1/√fan_in, +1/√fan_in).
- **B (output-side factor), out × r** — **exact zeros**, by convention,
  not drawn from the stream.

Geometry is derived from the parent's own config and checked against its
actual arrays at generation — measured, never assumed. For the current
parent (L=6, D=512, MLP=1408): 23,552 adapter parameters per layer,
**141,312 in total — 0.72% of the 19,692,080-parameter backbone** —
serialised as `adapters.bin` (565,272 bytes: a 24-byte header pinning
format version and geometry, then the f32 parameters in fixed stream
order) with `adapters.json` describing the layout.

### 3.3 Zero effective weight change at birth — the law

Because B is zero, every effective delta `B·A` is exactly the zero matrix,
for every adapter point and every input. This is not argued from the
convention; it is **computed in full** by the generator and again by the
verifier, and the measured maximum |delta| — **0, exactly** — is recorded
on the birth certificate (`adapter_delta_max_abs: 0`). Consequences:

- The newborn's behaviour is the parent's behaviour **identically**. The
  prototype proves this end-to-end: on 135 ACE probe items across three
  sets, the newborn's raw generations are byte-identical to the parent's,
  scores equal (evidence file). Any divergence would be a defect in the
  init convention, not an acceptable adapter effect (Andrei, 23:42).
- The child's uniqueness at birth is **potential**: its adapter
  parameters are distinct from every other child's and re-derivable from
  its seed (§5), but they do nothing — yet. Individuality is what the
  child's own training makes of them (§8).

## 4. Retired: the v0 perturbation mechanism

v0.1 generated a child by multiplying every learned parameter of the
parent by a seeded factor in [1−amp, 1+amp] (amp 0.02). It proved the
foundation machinery (governance, certificates, byte-exact re-derivation,
uniqueness) — and its premise was wrong. Perturbing every weight puts the
parent's *learned skills* at risk in exchange for instant difference: the
child's behaviour at birth was measurably *not* its parent's, and nothing
in the design could say which skills survived. Difference bought by
damage is not individuality. Andrei's correction (23:40) retired it the
same night it was built; the mechanism is removed from the tool, and this
section is its record. The v0 artefacts and evidence remain on the box
(`/root/cordon-nova/`) as design history.

## 5. Seeds and uniqueness

```
seed_material = parent_manifest_sha256 | moliboo_id | character_sha256 | birth_nonce
seed_hash     = sha256(seed_material)
seed          = integer fold of seed_hash (first 32 hex digits, x31 fold)
stream        = InfRng(seed)            // Park-Miller LCG, integer-exact
```

- The stream draws **only the A factors**, in fixed order: layer 0..L−1;
  per layer A_wo then A_w2. (B blocks are the constant zero, not drawn.)
  The same (parent, seed) therefore re-derives the child's adapters
  **byte-identically** on the recorded toolchain (the certificate pins
  `cordon-1.10.0`). Verification is an exact regeneration and hash
  comparison, not a statistical check.
- Uniqueness has three layers. **By construction:** the birth nonce comes
  from a per-parent sequence that never repeats, so seed material never
  repeats. **By assertion:** a batch refuses to complete if two children
  share an adapter init hash (`UNIQUENESS VIOLATION` stop). **By
  evidence:** every batch writes `batch_report.json` listing each child's
  adapter hash, the shared backbone hash, and the distinct / re-derived /
  zero-delta flags.
- Prototype evidence: 8 children from one parent — one backbone hash
  (the parent's), **8 distinct adapter init hashes, 8/8 re-derived
  byte-identical, 8/8 deltas exactly zero**; the standalone child and
  batch child-1 (same inputs) produced the identical adapter hash across
  separate runs.
- The seed fold and the LCG reduce the seed space (the runtime RNG state
  is 31-bit). Uniqueness does not rest on the seed space being large; it
  rests on nonces never repeating for a parent and on the tool asserting
  distinct adapter hashes across every batch it generates.

## 6. The birth certificate and the birth artefact

A birth artefact is a directory frozen under the house discipline
(manifest + `verified` mark = sha256 of the manifest), containing:

| File | Contents |
|---|---|
| `model.cinf` | the backbone — byte-identical to the parent's `model.cinf` |
| `adapters.bin` | the child's adapter parameters (binary, §3.2) |
| `adapters.json` | the adapter layout: points, rank, geometry, init conventions, measured delta |
| `birth_certificate.json` | the certificate (below) |
| `memory.jsonl` | the child's memory store (§7) — genesis record only at birth |
| `cursor.txt` | `cordon-nova-birth`, step 0, parent hash, seed hash, child ID |
| `SHA256SUMS.txt`, `verified` | manifest over the six files above + its mark |

The certificate records: child ID (`<moliboo_id>-nova-<nonce>`), Moliboo
ID, parent name, **parent manifest sha256**, parent checkpoint path (a
locator — the hash is the identity), **backbone sha256**, character
sha256, birth nonce, seed-material sha256, the parent geometry (L, D,
MLP) and adapter rank, both init conventions, adapter parameter count,
**adapter delta max abs (0)**, **adapter init sha256**, memory genesis
sha256, birth timestamp (UTC, supplied by the governing driver so the
tool stays a pure function), governance status at birth, mechanism name,
and the toolchain version.

`nova_gen verify CHILDDIR REGISTRY` re-checks everything, at any later
date: artefact integrity; parent integrity and identity against the
certificate; the parent's **current** registry status (a child whose
parent line is later quarantined is flagged at verification, not silently
still-valid); backbone byte-identity against certificate *and* parent;
seed reproduction from the certificate's own fields; adapter
re-derivation from (parent manifest, child seed), byte-identical to the
certificate and to disk; and the adapter delta, recomputed and required
to be exactly zero.

## 7. Identity and memory

**Identity.** A Nova's identity is its birth certificate: child ID,
parentage by hash, its seed provenance, and — as it grows — its own
scoreboard row (§10). Identity is not a weight pattern; the backbone is
shared with its parent and siblings by design. What makes this child
*this* child is the recorded birth, its own adapters, and its own memory.

**Memory.** Each child has its own memory store, `memory.jsonl`, inside
its birth artefact. It opens with a **genesis record** (the birth entry:
child ID, timestamp) and **zero episodic entries**; the child's first
memory is its own birth. The store is append-only in discipline: growth
appends episodic entries from the child's own experience, and any growth
that is frozen as a checkpoint re-freezes the artefact manifest under the
house discipline, so memory tampering is as detectable as weight
tampering.

The privacy boundary is architectural, and it is the standing one:
**Pandora is shared, Nodus is private, never merged.** A child's memory
is private to that child — it is never merged into shared knowledge
(Pandora), never copied to a sibling, and never read by the generator of
another child (whose inputs are exactly the three of §2). A parent does
not inherit its child's memory either: descent is of *verified model
state*, not of recollection. (Prototype scope: the genesis record and the
frozen store; the growth-append machinery is lifecycle work, §12.)

## 8. The adapter training path — how a Nova grows

Growth trains **adapters only**. The backbone is frozen — not by policy
but by check: an adapter-training burst hashes the backbone before and
after, and a burst that changes one backbone byte invalidates the child's
checkpoint. The training machinery is the same ACE mastery machinery as
any Cordon model — operations first, mastery-gated on unseen operands,
bursts from verified checkpoints, regression → quarantine — pointed at
the adapter parameter set (141,312 parameters for the current parent)
instead of the full weight set. A Nova's small trainable scale is the
point: it grows inside one Moliboo's domain, on the Oasis pack model —
the backbone stays small and general in skill; the child's adapters are
where its world is learned.

**Conversion point (stated, not built):** a birth artefact carries no
optimiser state and the current ACE burst tool trains full checkpoints.
An adapter-aware burst path (load backbone + adapters, optimise adapters
only, freeze adapter checkpoints under house discipline) is future work
(§12); v1.0 children are birth artefacts whose growth path is specified,
not yet exercised.

**A grown Nova's verified state is the pair** (backbone manifest hash,
adapter checkpoint hash). Before a Nova can parent, that pair must be
*measured* (its own probes, its own scoreboard row) and entered in the
lineage registry as canonical under the same rule as any checkpoint:
demonstrated improvement and approval (§9). Its children then inherit
*its* backbone-plus-adapters state as their backbone — the parent's full
verified self, frozen at the moment of parenting — with adapters of
their own. Descent composes; the law does not relax.

## 9. Governance — who may parent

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

The doctrine is recursive: a Nova's own grown state (§8) re-enters the
same rules. A Nova may parent a Nova only when its own verified state
stands canonical. Grandchildren obey the same law as children.

Prototype registry at v1.0: `cordon-one-v1-s90163` — canonical (the
served line's head). `atomic-pv-l1-a1` — experimental (real unseen-operand
gain, advancement denied on the phrasing verdict; it cannot parent, and
the prototype proves the denial under the v1 tool: govern → DENY,
generate → DENY, no artefact written). `v2gate-s2400` — experimental
(gate FAILED; its line never advanced).

## 10. Lifecycle

- **Birth:** governed generation (§3, §9) → birth artefact + certificate.
  The newborn's behaviour is the parent's behaviour, identically (§3.3).
- **Growth:** adapter-only training under the ACE mastery machinery (§8);
  memory accrues in the child's own store (§7). Each frozen growth state
  is a checkpoint of the pair (backbone, adapters) under house
  discipline.
- **Record:** every Nova carries its own scoreboard row — birth (parent,
  backbone hash, adapter hash, delta 0), then each measured result with
  the fraction attached (score · parameters · training tokens · serving
  memory · verification status). An unmeasured Nova is recorded as
  unmeasured.
- **Standing:** a Nova's measured status is inherited by nothing. A child
  of a proven parent is born with the parent's *skills* (the backbone)
  but not its parent's *marks*: its own results are its own, earned on
  its own probes. What it inherits is competence; what it must earn is
  standing.

## 11. Honest scoping — a Nova today vs a Nova from a mature line

**Today (v1.0):** the only canonical parent is the V1 line (served
checkpoint s90163: strict battery neural 1/50, tool-assisted 18/50 — a
parent that cannot yet do arithmetic reliably). A Nova generated today is
therefore a provenance-complete child *of an immature parent*: it behaves
exactly as its parent behaves — the prototype's probes make this concrete
(parent 0/15, 0/60, 1/60 on the ACE atomic sets, the child identical on
every item, because the V1 line never trained on those families) — and
its individuality is entirely potential: 141,312 seeded parameters that
do nothing until they are trained. What v1.0 proves is the foundation
revised to Andrei's design: preserved backbone (hash-proven), zero-effect
adapter init (computed, not assumed), governed generation, uniqueness of
the adapter seed-space, byte-exact re-derivation, certificates, private
memory.

**As the line matures:** the mechanism does not change — the inheritance
does. When the canonical line carries the atomic programme's mastered
operations (place value, carrying, borrowing, chaining, each proven on
unseen operands and surviving rewording), a Nova is born from *that*
line: its backbone is that competence, intact, and its growth begins
where its parent's proof ends. Cordon Nova is built now, while the
parent is young, so that the birth machinery is already proven —
governed, sealed, boring — on the day the first worthy parent arrives.

## 12. Key decisions (v1.0)

1. **Backbone preserved, byte-identically.** Inheritance is literal: the
   parent's verified weights, copied and hash-proven. Skills are never
   put at risk by birth.
2. **Uniqueness is potential at birth.** The child's only unique
   parameters are its seeded adapters — distinct and re-derivable — and
   their effect at birth is exactly zero. Individuality comes from
   individual development (adapter training on the child's own
   experience), never from arbitrary damage (the retired v0 premise, §4).
3. **Zero-B init is a measured law, not a convention claim.** The
   effective delta is computed in full at generation and verification;
   the certificate records the measured 0; probe identity is the
   end-to-end check, and any divergence is a defect.
4. **Seed = provenance for the adapters:** everything that makes the
   child's parameters *this* child's (parent hash, Moliboo ID, character
   hash, nonce) is in the seed material, whose hash is on the
   certificate. Anyone holding the parent and the certificate can
   re-derive the child's adapters; no one can re-derive them from
   anything else.
5. **Declared character only; memory is private and starts empty.**
   Character conditioning enters through the declared descriptor's hash;
   private content is not a generation input — architecturally, not by
   policy — and no memory crosses between parent, child and siblings.
6. **Governance before generation:** integrity → registration →
   canonical status, hard stops in that order, denial before any write.
7. **Birth artefact ≠ grown checkpoint:** no optimiser state at birth;
   growth is adapter-only training (§8), and a grown Nova's verified
   state is the (backbone, adapter-checkpoint) pair.

## 13. Open work

- Adapter-aware path in `ace_model.cor burst` (frozen-backbone load,
  adapter-only optimisation, adapter checkpoint freezing, backbone
  hash-check around every burst) so a Nova can take its first training
  step.
- First adapter-development measurement: a newborn trained briefly on a
  declared-domain micro-curriculum — does behaviour move only where the
  adapters point, with backbone skills (re-probed) intact?
- Memory growth machinery: the append + re-freeze discipline of §7 as a
  tool, with per-entry provenance.
- Production birth registry (per-parent nonce counters as a governed
  service rather than a batch argument), and the registry's own change
  governance (who may mark a checkpoint canonical, recorded where).
- Character conditioning beyond the seed (declared-domain data packs as
  the child's first curriculum, via Oasis packs) — design only, after
  the atomic programme's mastery machinery is the growth path.
