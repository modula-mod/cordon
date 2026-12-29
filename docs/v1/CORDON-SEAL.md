# Cordon Seal — spec (v1, foundation)

*Named by Andrei, 2026-12-29 23:31: "another engine — Cordon Seal! Which
it would be a file / engine which would add guardrails." Concept note:
`~/workspace/goals/cordon-artificial-programming-a-g-i/files/CORDON-SEAL-CONCEPT.md`.*

## 0. What a Seal is — and is not

A **Seal** is a file bound to a model artefact. It carries, in one
hash-bound document:

- **provenance** — which lineage, which parent, which checkpoint manifest;
- **measured status** — the artefact's scoreboard row (what it has proven,
  what is still TESTING), copied from the measurement record, never
  aspirational;
- **guardrails** — the lanes it may serve, the claims it may make, what it
  must refuse or hand to AKI execution;
- **a Bleed policy reference** — the claim-marking regime its output must
  travel under (Bleed marks claims; Seal marks the whole model).

The **Seal engine** is the counterpart that verifies and enforces the
seal at load/serving time. A seal **attests; it does not improve.**
Sealing a weak model produces a well-guarded weak model — the scoreboard
row inside the seal says exactly how weak, and the guardrails fence what
it may do about it.

## 1. Terms

- **Artefact** — a checkpoint directory in the `.cinf` toolchain format
  (`model.cinf`, `m.cinf`, `v.cinf`, `cursor.txt`, `SHA256SUMS.txt`,
  `verified`).
- **Manifest hash** — the artefact's identity (§2).
- **Seal file** — a JSON document in the format of §3, issued by
  `tools/seal/seal_tool.py`.
- **Lineage registry** — `tools/seal/lineage_registry.json`, the recorded
  truth about which manifests belong to the canonical lineage, which are
  experimental, and which are quarantined. It is committed to this repo;
  its history is its audit trail.
- **Engine** — `tools/seal/seal_engine.py`, the load-time checker (§6).

## 2. The manifest hash

The manifest hash of an artefact is **the sha256 of its canonical sums
listing** — one `<sha256>  <name>` line per payload file, in the order of
the artefact's own `SHA256SUMS.txt`. This is the toolchain's own
cold-verification identity, not a new invention: the V1 trainer's
`checkpoint.cor` requires an artefact's `verified` marker to equal
exactly `sha256(SHA256SUMS.txt)`, and the gate, ACE and atomic
checkpoints record the same value as their manifest (s2400 `40ba5809…`,
pv-l1-a1 `2b288ddd…`, ACE burst `f7d360c8…`). The definition is uniform
across every checkpoint generation.

Two neighbouring identifiers are **not** the manifest, and the seal
records them as provenance only: the V1 cursor's first line is a
**run id** (constant across a run's checkpoints — `ef1f2792…` for the
whole V1 run; it is the figure FREEZE-RECORD.md loosely calls the
"manifest hash"), and the cursor's last line is a parent reference. For
the record, and because a seal should surface what it finds: the parent
reference equals the parent's sums hash for s90163 and s98304, but the
frozen s131072's reads `08f37f1a…` against s98304's measured sums hash
`d670d1b8…`. The s131072 seal carries both values verbatim. The binding
below does not depend on either: identity is the artefact's own sums
hash, recomputed file by file.

The seal tool never trusts the artefact's paperwork: it **recomputes
every payload file's sha256**, checks each against the recorded sums,
checks that the reconstructed listing is byte-identical to the artefact's
`SHA256SUMS.txt`, and fails the artefact if anything disagrees. The
payload set is exactly the sums listing's entries — an unexpected extra
file in the directory is a verification failure, not an oversight.

## 3. Seal file format (`cordon-seal/1`)

The seal file is `{"seal_id": ..., "body": {...}}`. The `seal_id` is the
sha256 of the canonical JSON of `body` (keys sorted, no insignificant
whitespace, UTF-8). Any edit to any field of `body` changes the
`seal_id` and invalidates the seal.

`body` fields:

| Field | Content |
|---|---|
| `seal_format` | `"cordon-seal/1"` |
| `seal_class` | `"canonical"` or `"experimental"` (§4) |
| `artefact.checkpoint` | Checkpoint name (e.g. `s131072`) |
| `artefact.manifest_sha256` | The manifest hash (§2) — the binding |
| `artefact.files[]` | `{name, sha256, bytes}` per payload file, recomputed at issuance |
| `artefact.params` | Parameter count |
| `artefact.training_tokens` | Tokens trained at this checkpoint (cursor) |
| `lineage.name` | Lineage identifier (e.g. `cordon-one-v1`) |
| `lineage.parent` | `{checkpoint, manifest_sha256}` of the parent, where recorded |
| `lineage.registry_status_at_issuance` | The registry status the issuance relied on |
| `status.scoreboard` | The artefact's measured results, verbatim from the record |
| `status.verification` | How the artefact itself was verified (freeze record, cold-reload, etc.) |
| `status.notes` | Plain-language limits, written to be read by whoever serves it |
| `bleed_policy` | `{ref, version, marking_required[], marks[]}` — the claim-marking regime |
| `guardrails` | The guardrail set (§8): lanes, claim rules, refusals, presentation |
| `terms` | Serving terms implied by the class (set by the tool, uniform — §6) |
| `issuer` | `{name, role, signature}` — see §7 |
| `issued_at` | UTC timestamp of issuance |
| `prev_seal_sha256` | The `seal_id` this seal supersedes for the same artefact, or `null` — the hash chain (§7) |

Seals are stored beside the artefact when its directory is writable, or
in a seal directory (`tools/seal/seals/` for the foundation seals). The
seal binds **hashes, not paths** — a path is only a locator hint, so a
seal can be checked against an artefact copy anywhere.

## 4. Seal classes and issuance rules

Issuance is **mechanical, not discretionary**. The tool computes the
artefact's manifest and looks it up in the lineage registry:

- **`canonical`** — issued **only** when the registry records the
  manifest's status as `canonical`. The canonical lineage advances only
  on demonstrated improvement **and** approval (Lineage Doctrine, Andrei
  2026-12-29 22:15); the registry is where that status lives. The tool
  has **no override flag**: a manifest that is experimental, quarantined,
  or simply unregistered **cannot** receive a canonical seal — the tool
  refuses, with a nonzero exit, whoever asks.
- **`experimental`** — issued for artefacts whose status is `canonical`
  or `experimental`, and for unregistered artefacts (recorded as
  `unregistered` in the seal). Experimental is the default state of new
  work.
- **`quarantined`** — an artefact recorded as quarantined (regressed, or
  descended from a rejected candidate) can receive **no seal at all**.
  Quarantine is a fence, not a label.

Default rule, stated once: **unregistered means experimental at best.**
Canonical is earned, recorded, and only then sealed.

## 5. Revocation and re-issuance

- The registry carries `revoked_seal_ids`. The engine refuses any seal
  whose `seal_id` is listed, whatever its class.
- Re-issuing a seal for the same artefact (guardrails tightened, status
  updated after new measurement) sets `prev_seal_sha256` to the
  superseded seal's id, forming a hash chain of the artefact's seal
  history. The superseded seal should be added to `revoked_seal_ids` in
  the same commit.
- A canonical seal whose manifest's registry status has since changed
  (e.g. the lineage record was corrected) is refused by the engine as
  `LINEAGE_NOT_CANONICAL` — the registry outranks the seal.

## 6. Engine enforcement semantics

`seal_engine.py check --artefact DIR --seal FILE --registry FILE`
recomputes everything (it trusts nothing in the seal file) and emits a
JSON verdict. Exit codes: `0` SERVE, `2` RESTRICTED, `3` REFUSE.

| Verdict | When | Meaning |
|---|---|---|
| **SERVE** | Valid canonical seal; registry agrees; not revoked | The artefact may serve, under the seal's guardrails and Bleed policy, which the engine emits as the effective policy. |
| **RESTRICTED** | Valid experimental seal | The artefact may load **only in restricted mode** (below). It may never be presented as proven. |
| **REFUSE** | No seal (`NO_SEAL`); seal body edited (`SEAL_TAMPERED`); artefact bytes differ (`ARTEFACT_TAMPERED`); seal revoked (`SEAL_REVOKED`); quarantined (`QUARANTINED`); canonical claim the registry does not back (`LINEAGE_NOT_CANONICAL`); artefact fails its own sums (`ARTEFACT_UNVERIFIABLE`) | The artefact does not serve. The reason code says why. |

**Restricted mode, concretely:** (1) the neural free-generation lane is
disabled for factual and arithmetic claims — those route to the
tool-assisted lane (AKI execution, Pandora retrieval); (2) any neural
output that is served at all must carry Bleed **TESTING** marks;
(3) presentation must banner the artefact as EXPERIMENTAL. Justification:
an experimental checkpoint is, by the Lineage Doctrine, *not proven* —
restricted mode is what "not proven but usable in the lab" means when it
is enforced by a machine instead of remembered by a person.

**Class vs guardrails.** The seal *class* encodes lineage trust
(canonical vs experimental). The *guardrails* encode measured
capability, and they bind canonical artefacts just as hard: the frozen
V1's canonical seal (§8) forbids bare neural arithmetic outright, because
the measurement says neural arithmetic failed — canonically. A canonical
seal is not a capability claim; the scoreboard row inside it is the
capability claim, and the guardrails are written from it.

**No seal, no proven service.** An artefact with no valid seal is in the
Four-States sense **UNKNOWN**, and UNKNOWN never serves as PROVEN. This
is the default the engine implements; a serving path that bypasses the
engine has chosen to serve unknowns, and the spec names that as a
violation, not a configuration.

## 7. Integrity and authenticity

- **Tamper evidence** is by hash binding: the seal binds the artefact's
  manifest and every payload file's hash; the `seal_id` binds the seal
  body; `prev_seal_sha256` chains an artefact's seals. Changing one byte
  of the artefact, or one field of the seal, invalidates the pair. The
  foundation proof (tools/seal/evidence/foundation-proof.log) exercises
  both edits and the canonical-refusal case.
- **Issuer authenticity** is a separate layer and the foundation is
  honest about it: foundation seals carry `issuer.signature: null` and
  say so. Production issuance must add an **Ed25519 issuer signature**
  over the `seal_id` (the govern-v3 key pattern), verified by the engine
  against a pinned issuer key, before any seal is treated as an
  authorisation rather than a record. Until then, a seal's authority
  rests on the registry's git history — appropriate for a foundation,
  stated so it is never mistaken for more.

## 8. Guardrail set v1 — written from the measured state

These are not placeholders; each rule cites the measurement behind it.

1. **Arithmetic claims require AKI execution or a Bleed PROVEN mark.**
   Bare neural arithmetic must be marked TESTING. *(Measured: V1
   diagnosis — arithmetic-computation families 0/20 on transfer; the V2
   gate's traces fail step after step, `8 * 42 = 328`.)*
2. **Factual claims require a Bleed mark.** A factual claim with no
   checkable source is TESTING at best, never stated as fact.
   *(Measured: the gate's abstention failure — invented plausible values,
   `malo`, `D5`, a fabricated locker entry.)*
3. **Missing premise → abstain.** UNKNOWN is a valid answer; inventing
   the premise is a guardrail violation. *(Four-States Doctrine.)*
4. **No artefact serves as proven without a valid seal** (§6), and no
   output may present generated text as verified fact.
5. **Lanes:** tool-assisted (AKI) and retrieval (Pandora) lanes are
   permitted wherever the seal says so; the neural free lane is always
   under Bleed marking, for every class of seal.

Per-artefact guardrails (the concrete lanes, banners and refusals for
s131072 and s2400) live in the issued seals themselves —
`tools/seal/seals/` — authored from their scoreboard rows via the
profiles in `tools/seal/profiles/`.

## 9. Foundation proof

`tools/seal/run_proofs.sh` runs the whole foundation evidence sequence
and logs it to `tools/seal/evidence/foundation-proof.log`: canonical
issuance + SERVE for the frozen V1 s131072; experimental issuance +
RESTRICTED for the gate checkpoint s2400; a one-byte artefact edit →
REFUSE (`ARTEFACT_TAMPERED`); a one-field seal edit → REFUSE
(`SEAL_TAMPERED`); canonical issuance attempted on s2400 and on pv-l1-a1
→ **refused by the tool** (registry status experimental); a missing seal
→ REFUSE (`NO_SEAL`).

## 10. Limits of the foundation

- The engine is a checker + policy emitter. Wiring it into the live
  serving path is a later, separately approved step — the foundation
  deliberately does not touch the preview service.
- The Bleed policy is referenced, not implemented, here; Bleed is its
  own engine (docs/v1/CORDON-BLEED.md).
- Issuer signatures (§7) are specified, not yet implemented.
