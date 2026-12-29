# Cordon Seal — spec (v2, signed)

*Named by Andrei, 2026-12-29 23:31: "another engine — Cordon Seal! Which
it would be a file / engine which would add guardrails." Concept note:
`~/workspace/goals/cordon-artificial-programming-a-g-i/files/CORDON-SEAL-CONCEPT.md`.*

> ## STATUS: INTEGRITY PROTOTYPE
>
> Andrei's ruling (2026-12-29 23:42): *"An unsigned hash detects
> accidental tampering, but cannot establish authority against someone
> who can rewrite both the seal and its digest. Until that is
> implemented, keep Seal labelled as an integrity prototype."*
>
> The label comes off **only** when both of these are live and proven:
> (1) Ed25519 signing with a trusted verification key pinned in the
> engine (§7), and (2) enforcement of the engine's verdict in the
> serving path (§11). The status of each is recorded in §10; the label
> stays until both read *live and proven*.
>
> **Removal conditions met — 2026-12-29 23:52 UTC.** (1) Signing is
> live and proven: the signed proof run (§9) lands every case,
> including the consistent body+digest rewrite, on its expected
> verdict. (2) Serving-path enforcement is live and proven: the
> preview's unit starts the artefact only through the Seal guard, the
> guard's first verdict on the live artefact is SERVE, and the preview
> answers through the proxy (§11). The INTEGRITY PROTOTYPE label is
> therefore lifted by its own condition; this block remains as the
> record of what the label required and when it was satisfied.

## 0. What a Seal is — and is not

A **Seal** is a file bound to a model artefact. It carries, in one
hash-bound, issuer-signed document:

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
  `tools/seal/seal_tool.py` and signed by the issuer (§7).
- **Lineage registry** — `tools/seal/lineage_registry.json`, the recorded
  truth about which manifests belong to the canonical lineage, which are
  experimental, and which are quarantined, plus the revocation lists
  (`revoked_seal_ids`, `revoked_key_ids`). It is committed to this repo;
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

## 3. Seal file format (`cordon-seal/2`)

The seal file is `{"seal_id": ..., "body": {...}, "signature": {...}}`.
The `seal_id` is the sha256 of the canonical JSON of `body` (keys sorted,
no insignificant whitespace, UTF-8). Any edit to any field of `body`
changes the `seal_id` and invalidates the seal.

The `signature` block is the envelope's authority layer (§7):
`{"algorithm": "Ed25519", "key_id": <sha256 of the issuer's raw public
key>, "value": <base64 Ed25519 signature over the canonical JSON of
body>}`. Because the signature covers the canonical body, it covers the
seal_id derived from it: rewriting the body *and* recomputing the digest
consistently still fails, at signature verification.

`body` fields:

| Field | Content |
|---|---|
| `seal_format` | `"cordon-seal/2"` |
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
| `issuer` | `{name, role, key_id, signature_note}` — the signature itself is in the envelope (§7) |
| `issued_at` | UTC timestamp of issuance |
| `prev_seal_sha256` | The `seal_id` this seal supersedes for the same artefact, or `null` — the hash chain (§5) |

Seals are stored beside the artefact when its directory is writable, or
in a seal directory (`tools/seal/seals/` for the repo seals; the serving
runtime keeps its own installed copies, §11). The seal binds **hashes,
not paths** — a path is only a locator hint, so a seal can be checked
against an artefact copy anywhere.

**Format history.** `cordon-seal/1` seals (the foundation issuance)
carried `issuer.signature: null` — hash-bound integrity records with no
authority layer. The engine now refuses them (`SIGNATURE_MISSING`): an
unsigned seal establishes no authority. The two foundation seal_ids are
recorded in the registry's `revoked_seal_ids`, and their signed
`cordon-seal/2` successors chain to them via `prev_seal_sha256`.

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
- The registry also carries `revoked_key_ids` — issuer keys whose every
  seal is refused (`KEY_REVOKED`), whatever its signature. This is the
  compromise response; see §7.
- Re-issuing a seal for the same artefact (guardrails tightened, status
  updated after new measurement, or re-signing under a rotated key) sets
  `prev_seal_sha256` to the superseded seal's id, forming a hash chain of
  the artefact's seal history. The superseded seal should be added to
  `revoked_seal_ids` in the same commit.

## 6. Engine enforcement semantics

`seal_engine.py check --artefact DIR --seal FILE --registry FILE`
recomputes everything (it trusts nothing in the seal file) and emits a
JSON verdict. Verification order: seal parses → body hashes to `seal_id`
→ **issuer signature verifies under a pinned trusted key (§7)** →
artefact hashes match the seal → seal and key not revoked → registry
agrees with the claimed class. Exit codes: `0` SERVE, `2` RESTRICTED,
`3` REFUSE.

| Verdict | When | Meaning |
|---|---|---|
| **SERVE** | Valid signed canonical seal; registry agrees; nothing revoked | The artefact may serve, under the seal's guardrails and Bleed policy, which the engine emits as the effective policy. |
| **RESTRICTED** | Valid signed experimental seal | The artefact may load **only in restricted mode** (below). It may never be presented as proven. |
| **REFUSE** | No seal (`NO_SEAL`); seal body edited (`SEAL_TAMPERED`); **no signature (`SIGNATURE_MISSING`); signature fails (`SIGNATURE_INVALID`); signing key not pinned in the engine (`SIGNATURE_UNTRUSTED_KEY`); issuer key revoked (`KEY_REVOKED`)**; artefact bytes differ (`ARTEFACT_TAMPERED`); seal revoked (`SEAL_REVOKED`); quarantined (`QUARANTINED`); canonical claim the registry does not back (`LINEAGE_NOT_CANONICAL`); artefact fails its own sums (`ARTEFACT_UNVERIFIABLE`) | The artefact does not serve. The reason code says why. |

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

## 7. Signing: authority, custody, rotation, revocation

Andrei's ruling (2026-12-29 23:42): the next essential step is *"Ed25519
signing with a trusted verification key… An unsigned hash detects
accidental tampering, but cannot establish authority against someone
who can rewrite both the seal and its digest."* This section is that
step, implemented.

**The signature.** Since format `cordon-seal/2`, every seal carries an
Ed25519 signature over the canonical form of its body (§3), made by the
issuer key. The engine verifies it against the **trusted verification
keys pinned in the engine itself** (`TRUSTED_KEYS` in
`seal_engine.py`) — never against a key read from the seal. A seal
cannot bring its own trust: a signature under any other key is
`SIGNATURE_UNTRUSTED_KEY` if it names an unknown key, and
`SIGNATURE_INVALID` if it names the trusted key but was made by another.

**Separation of signing authority from the serving process** (Andrei,
2026-12-29 23:45 — binding):

- Signing happens **only** in the operator context: `seal_tool.py`,
  invoked by an operator/agent step, reads the issuer private key. The
  serving path — the preview service, its unit file, its environment,
  its working tree — contains **no private key, no path to one, and no
  code that could use one**. The engine and the serving guard hold only
  the pinned public verification key, which is public by design and
  ships in this repo.
- The issuer private key lives at
  `/root/.cordon-seal/issuer-ed25519.private.pem`: a **root-only file
  (mode 0600) in a root-only directory (mode 0700)**, outside the repo
  and outside the serving tree (`/srv/cordon-one/`). It is never copied,
  printed, logged, or committed. The issuance tool refuses to sign with
  a key file that has any group/other permission bits.
- Permission reality, stated plainly: the preview service currently runs
  as root, so filesystem permissions separate the key from every
  non-root context and from the service's own tree and environment, but
  no permission bit can hide a file from root itself. The structural
  guarantee is that the serving process is never *given* the key — not
  in its unit, not in its environment, not in its working directory —
  and the engine it invokes has no signing capability at all (verify
  only). If the service is ever moved to a dedicated user, the 0600
  root-only key becomes unreachable to it by permission as well.
- Current issuer key: `key_id`
  `6853ebf898f00d55b5e211e174baa258593106752d784ce0fbd822fb09edfed3`
  (key_id := sha256 of the raw public key; the public key itself is the
  pinned value in `seal_engine.py`).

**Key rotation procedure** (planned rotation, no compromise):

1. Generate a new Ed25519 keypair in the operator context, to the same
   custody standard (root-only 0600, outside repo and serving tree).
   Compute its `key_id`.
2. Re-pin: add the new public key to `TRUSTED_KEYS` in
   `seal_engine.py` (a code change, committed and reviewed like any
   other), and redeploy the engine copies the serving path uses (§11).
   During the window, both keys verify — old seals still serve.
3. Re-issue every live seal under the new key. Each re-issuance chains
   to its predecessor via `prev_seal_sha256`; add the superseded
   seal_ids to `revoked_seal_ids` in the same registry commit.
4. Retire the old key: remove it from `TRUSTED_KEYS` (or, if there is
   any doubt about it, follow the compromise procedure instead). Seals
   still bearing the old key after retirement fail as
   `SIGNATURE_UNTRUSTED_KEY` — which is why step 3 comes first.
   Validity window: a seal is valid from `issued_at` until it is
   superseded-and-revoked, its key is retired or revoked, or its
   artefact's registry status changes — there is no silent expiry.

**Revocation procedure** (key compromise, or suspected compromise):

1. Add the compromised `key_id` to `revoked_key_ids` in
   `lineage_registry.json` and commit. The engine checks this list
   **before** signature validity, so every seal under the key —
   including perfectly signed ones — is refused as `KEY_REVOKED` from
   that moment. Artefacts sealed under a revoked key **never silently
   serve**: in the serving path they fall to the guard's refusal
   semantics (§11) until re-sealed.
2. Redeploy the registry copy the serving path reads (§11) — until this
   lands, the serving copy still trusts the key; treat that window as
   the incident it is.
3. Generate a fresh key (rotation step 1), re-pin (step 2), and
   re-issue the affected seals under the new key (step 3). The
   compromised private key is destroyed, never reused.
4. The revocation exercise in the signed proof run
   (`tools/seal/evidence/signed-proof.log`, step 13) demonstrates step 1
   against a scratch registry: a valid, untouched, correctly signed
   canonical seal is refused as `KEY_REVOKED` once its key is listed.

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

Per-artefact guardrails (the concrete lanes, banners and refusals) live
in the issued seals themselves — `tools/seal/seals/` — authored from
their scoreboard rows via the profiles in `tools/seal/profiles/`.

## 9. Proof runs

`tools/seal/run_proofs.sh` runs the foundation evidence sequence (v1,
unsigned) — log: `tools/seal/evidence/foundation-proof.log`.

`tools/seal/run_proofs2.sh` runs the signed sequence — log:
`tools/seal/evidence/signed-proof.log`: signed issuance for s131072
(canonical → SERVE), s2400 (experimental → RESTRICTED) and the served
s90163 (canonical → SERVE against the live artefact); the three
foundation tamper cases (one-byte artefact edit → `ARTEFACT_TAMPERED`;
one-field seal edit → `SEAL_TAMPERED`; canonical issuance for s2400 and
pv-l1-a1 → **refused by the tool**); **Andrei's authority attack** — body
rewritten *and* digest recomputed consistently → `SIGNATURE_INVALID`
(the hash chain alone was internally perfect; only the signature caught
it); an attacker key's signature under the real key_id →
`SIGNATURE_INVALID`, and under its own key_id →
`SIGNATURE_UNTRUSTED_KEY`; an unsigned `cordon-seal/1` seal →
`SIGNATURE_MISSING`; the key-revocation exercise → `KEY_REVOKED`; and a
missing seal → `NO_SEAL`. Every case landed on its expected verdict and
exit code.

## 10. Status against the INTEGRITY PROTOTYPE removal conditions

| Condition | Status |
|---|---|
| (1) Ed25519 signing, trusted key pinned in the engine | **Live and proven** — §7, signed proof run (§9) |
| (2) Enforcement in the serving path | **Live and proven** — wired 2026-12-29 23:52 UTC (§11); guard verdict SERVE on the live artefact, preview healthy through the proxy |

- The Bleed policy is referenced, not implemented, here; Bleed is its
  own engine (docs/v1/CORDON-BLEED.md).
- Foundation-era (v1) material remains in the record: the unsigned
  seals are revoked, not deleted — history is evidence.

## 11. Serving-path enforcement — the preview wiring (2026-12-29)

Wired 2026-12-29 23:52 UTC, after Phase 1 (signing) proved out, per
Andrei's ordering. The Cordon One preview (`cordon-one.service`,
127.0.0.1:18771, serving s90163 behind the proxy at 18772) now loads its
artefact **only through the Seal engine**.

**Runtime layout** — `/srv/cordon-one/seal/` holds installed copies of
the engine, the tool module it imports, the registry, the artefact's
signed seal, and the guard; this repo remains the source of truth and
the copies are refreshed from it on any change:

| Path | Role |
|---|---|
| `/srv/cordon-one/seal/seal_guard.sh` | The guard — the unit's `ExecStart` |
| `/srv/cordon-one/seal/seal_engine.py` | The engine (verify-only; pinned public key) |
| `/srv/cordon-one/seal/seal_tool.py` | Imported by the engine for manifest computation — no signing happens here; the tool's signing path is never invoked by the serving path and the issuer key is not present |
| `/srv/cordon-one/seal/lineage_registry.json` | The registry copy the guard enforces (revocation redeploys land here, §7) |
| `/srv/cordon-one/seal/s90163.canonical.seal.json` | The served artefact's signed canonical seal (issued in the signed proof run, §9) |
| `/srv/cordon-one/seal/cordon-one.service.pre-seal.bak` | The pre-wiring unit file (rollback) |
| `/srv/cordon-one/logs/seal-guard.log` | Every guard verdict, in full, per start |

**How it works.** The unit's `ExecStart` is the guard script. On every
service start the guard runs the engine against the artefact directory,
the seal and the registry, appends the full verdict to the guard log
(and a one-line summary to the launcher log), and **only on SERVE
(engine exit 0) execs the real server binary** with the same arguments.
The server process systemd tracks is therefore the genuine artefact
server, started only after verification.

**Refusal semantics.** Any non-SERVE outcome — RESTRICTED included,
since this unit serves a canonical artefact or nothing — means the
artefact is **not served**: the guard logs the refusal and exits 0
without starting the server, so the unit goes inactive rather than
entering a `Restart=on-failure` loop re-hashing the artefact every few
seconds. The preview's HTTP surface is then down, which is the loud,
honest state for an artefact that may not serve; the refusal and its
reason code are on record in the guard log. A revoked key (§7) lands
here the moment the updated registry copy is deployed: every start is
refused as `KEY_REVOKED` until the artefact is re-sealed.

**Separation, again.** The serving tree contains no private key and no
reference to one (§7): the guard invokes the engine in check mode only,
and the engine is verify-only by construction. Signing s90163's seal
happened in the operator context before installation; the installed
seal file is data, not authority — the engine re-verifies its signature
against the pinned key at every start.

**Post-wiring evidence (2026-12-29 23:52 UTC).** Guard verdict on the
live artefact at service start: **SERVE** (engine exit 0, signature
verified, logged in `seal-guard.log`). `systemctl is-active` → active;
the tracked process is the real `/srv/cordon-one/build/cordon-one
90163`. Backend `GET /` on 18771 → 200; proxy `GET /` on 18772 → 200;
a real session-open through the proxy (`POST /open`, the workspace's
own flow) → 303, the session-established redirect.

**Rollback (exact).** The wiring is a wrapper around the artefact, not
a change to it:

```
cp /srv/cordon-one/seal/cordon-one.service.pre-seal.bak \
   /etc/systemd/system/cordon-one.service
systemctl daemon-reload && systemctl restart cordon-one.service
```

That restores the pre-seal unit (direct `ExecStart` of the server
binary). The artefact, its seal and the `/srv/cordon-one/seal/`
directory are untouched by rollback; removing the wiring removes only
the check.
