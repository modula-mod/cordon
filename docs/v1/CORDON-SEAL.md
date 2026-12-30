# Cordon Seal — spec (v2, signed)

*Named by Andrei, 2026-12-29 23:31: "another engine — Cordon Seal! Which
it would be a file / engine which would add guardrails." Concept note:
`~/workspace/goals/cordon-artificial-programming-a-g-i/files/CORDON-SEAL-CONCEPT.md`.*

> ## STATUS: INTEGRITY PROTOTYPE — LIFTED BY ANDREI'S DECISION (2026-12-30 00:32), for Seal's verified artefact-authorisation boundary only; the broader Cordon preview remains RESEARCH PREVIEW
>
> Andrei's ruling (2026-12-29 23:42): *"An unsigned hash detects
> accidental tampering, but cannot establish authority against someone
> who can rewrite both the seal and its digest. Until that is
> implemented, keep Seal labelled as an integrity prototype."*
>
> The label comes off **only** when the conditions Andrei set are
> live and proven. The first pair — (1) Ed25519 signing with a trusted
> verification key pinned in the engine (§7), and (2) enforcement of
> the engine's verdict in the serving path (§11) — were met on
> 2026-12-29 at 23:52 UTC, and this block recorded the label as lifted.
>
> **Andrei overruled that lift (2026-12-30 00:06) and the label was
> reinstated.** His reasoning: *"The preview running as root means it
> can technically access the issuer key despite the intended
> separation."* A boundary that depends on the guarded process's good
> behaviour is a mechanism, not a boundary. The label now comes off
> only when ALL THREE of his v2 conditions are live and proven (§10):
> (1) serving runs under a dedicated unprivileged account; (2) that
> account is verified unable to read or replace trust material;
> (3) the bytes actually loaded by the server are bound to the
> verified seal.
>
> **Label lifted by Andrei's decision — 2026-12-30 00:32 UTC.**
> Reviewing the v2 evidence, Andrei ruled: *"I'd lift the prototype
> label for Seal's verified artifact-authorization boundary. The
> permission tests, signed revocation and live byte binding are
> exactly the evidence we needed."* The label was always the owner's
> to strike: this lift is his act on the evidence of §12, not an
> automatic consequence of the conditions being met — it replaces
> the builder's earlier "lifted by the condition" framing.
>
> **Scope of the lift.** It covers Seal's verified
> artefact-authorisation boundary ONLY. The broader Cordon preview
> remains labelled **RESEARCH PREVIEW**, as Andrei directed in the
> same ruling: *"Keep the broader Cordon preview labelled research
> preview, of course. Secure model delivery is now demonstrated;
> the model's intelligence still has to earn its own
> certification."* Secure delivery says nothing about intelligence:
> that certification is Fraction Plan Rung 1, still unclaimed.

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

Andrei's conditions, as they stand after his 2026-12-30 00:06 ruling
(the v1 pair — signing and enforcement, met 2026-12-29 23:52 UTC —
were necessary and are recorded in §§7, 9, 11; they were not
sufficient, because the serving process ran as root):

| # | Condition (Andrei, 2026-12-30 00:06) | Status |
|---|---|---|
| (1) | Serving runs under a dedicated unprivileged account | **Live and proven** — `cordon-one.service` runs as `cordon-serve` (uid 993, nologin) since the v2 switch, 2026-12-30 00:28 UTC (§12) |
| (2) | The serving account is verified unable to read or replace trust material | **Live and proven** — the negative-verification suite (`tools/seal/evidence/v2-negative-suite.log`): issuer-key read, and replacement attempts against the seal, engine, guard, registry, launcher binary, canonical artefact and released snapshot, all denied as `cordon-serve`; a revoked issuer key refuses the snapshot (`KEY_REVOKED`); a tampered seal body is refused (`SEAL_TAMPERED`) |
| (3) | The bytes actually loaded by the server are bound to the verified seal | **Live and proven** — the server loads the released, content-addressed snapshot (created root-side by the release process, §12), bind-mounted read-only over the load path; the swap test (`v2-swap-test.log`), the full rehearsal (`v2-rehearsal.log`) and the live post-switch hash through the server's mount namespace all show the loaded bytes equal the seal-bound hash |

All three conditions met at 2026-12-30 00:28 UTC; the label is
lifted per the status block at the head of this spec, and the lift
is flagged to Andrei explicitly.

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

## 12. v2 hardening — the genuine boundary (2026-12-30)

Andrei's 00:06 ruling set the bar: root serving made the §11
separation structural rather than real. His 00:17 refinements fixed
the design: no global weakening of the platform, snapshots belong to
the release process (not the serving guard), and the preview stays on
the v1 wiring until the whole negative suite passes. What follows is
the v2 record; all evidence is in `tools/seal/evidence/v2-*` and
`tools/seal/evidence/launcher-profile-audit.md`.

**The serving account.** `cordon-one.service` now runs as
`cordon-serve` (uid 993, nologin shell, home `/srv/cordon-one`) via
`User=`/`Group=` in the unit. The issuer private key stays at
`/root/.cordon-seal/` (0700 directory, key 0600) — the serving
account cannot traverse to it, and the serving tree holds no key, no
path to one, and no signing capability (the engine is verify-only).

**The snapshot model (Andrei, 00:17 — supersedes the first v2
draft, in which the guard created the snapshot).** The snapshot is
created by the authorised release process, root side, at release
time: `tools/seal/release_snapshot.sh` verifies the source artefact
(SERVE), copies it to a staging directory, verifies the copy, freezes
it (root-owned, dirs 0550 / files 0440, group `cordon-serve`
read-only) and publishes it at
`/srv/cordon-one/verified/<manifest_sha256>` — content-addressed by
the very hash the signed seal binds. The s90163 snapshot
(`802001d1…83b7`) was published 2026-12-30 00:20 UTC. The serving
guard (v3, `serve_guard.sh`) is reduced to **verify-then-load**: it
locates the snapshot by the seal's manifest hash, verifies THE
SNAPSHOT with the engine, and execs the server with the snapshot
bind-mounted read-only over the canonical artefact path. The guard
creates nothing in the serving path; the serving account cannot
create, replace or modify the snapshot (proven in the suite).

**The namespace problem and its scoped solution.** Binding the
snapshot requires a mount namespace, and Ubuntu's
`kernel.apparmor_restrict_unprivileged_userns=1` denies
unprivileged user-namespace creation. Per Andrei's no-global-
weakening rule, the sysctl is untouched and there is no broad
profile. Instead, a single path-scoped AppArmor profile
(`tools/seal/seal-unshare.apparmor`, deployed at
`/etc/apparmor.d/seal-unshare`) attaches to one dedicated,
root-owned copy of `unshare` at `/srv/cordon-one/seal/bin/unshare`
and carries the `userns` grant for that path only. The profile was
**independently audited** (a separate reviewer agent; full audit at
`tools/seal/evidence/launcher-profile-audit.md`). The audit's main
finding — the profile is path-based and the launcher was
world-executable, so any local user could have exec'd it — was
mitigated by filesystem permission: `bin/` is now
`root:cordon-serve 0710` and the binary `root:cordon-serve 0750`, so
only root and the serving group can exec it at all (verified: as
`nobody`, exec and even directory traversal are denied). The
audit's second finding — a `local/` include line as a silent
future-widening vector — was closed by removing the line and
reloading the profile. Scoping checks, all as `cordon-serve`:
system `unshare` userns → denied; the dedicated launcher → works;
a byte-identical copy of the launcher at another path → denied
(the profile is path-bound). The server's own internal namespaces
(its relay and worker unshares) run inside the guard's user
namespace, which the serving account owns — proven live in the
rehearsal and in production after the switch.

**One permission consequence, recorded honestly.** The server's
startup contract (`m01_require(..., "data directory")` in its
source) chmods its job-scratch directory `build/one-sandbox` — the
scratch its jailed compile/run jobs write to. As a non-owner it
could not, and refused to start in the first rehearsal
(`MODEL01_STOP data directory`). The directory is server-managed
runtime scratch, not trust material — the same class as
`checkpoints/v1/private`, which the account already owns — so
ownership passed to `cordon-serve:cordon-serve` (0700). The server
binary, the compiler and everything else under `build/` remain
root-owned and unwritable by the account.

**The negative suite** (`tools/seal/evidence/v2-negative-suite.log`,
13 checks, all as `cordon-serve`, write attempts made as
non-destructive append-opens, with a post-suite engine re-verification
proving nothing changed): issuer-key read — denied; replacement of
the seal, engine, guard, registry, launcher, canonical artefact —
denied; modification of, and file creation in, the released
snapshot — denied; file creation in the seal directory — denied;
revoked issuer key — snapshot refused (`KEY_REVOKED`); tampered seal
body — refused (`SEAL_TAMPERED`; the consistent body+digest rewrite
remains the §9 `SIGNATURE_INVALID` case); positive control — the
real snapshot SERVEs. One harness note: the suite's first run
expected `SIGNATURE_INVALID` for the tampered body; the engine in
fact refuses earlier, at the body-hash check, with `SEAL_TAMPERED` —
the expectation was corrected and the standalone re-run's verdict is
recorded with the log. The failure was the test's, not the engine's,
and the record says so.

**Swap resistance** (`v2-swap-test.log`): with the snapshot
bind-mounted over a scratch load path, replacing the underlying
file — even as root — after verification does not change what is
read through the mount: the hash stays the seal-bound
`6cbe9fc7…fe38` before and after the swap.

**Rehearsal before switch** (`v2-rehearsal.log`): the complete v2
stack ran as `cordon-serve` in an isolated network namespace (the
live preview untouched): guard locate + verify (SERVE), backend
`GET /` → 200, the server's own `READY step=90163
sha256=6cbe9fc7…fe38` line, and the loaded bytes hashed through the
server's mount namespace equal to the seal-bound hash.

**The switch** (2026-12-30 00:28 UTC, `v2-switch.log`): the unit
gained `User=cordon-serve`/`Group=cordon-serve`; the restart came up
with MainPID owned by `cordon-serve`, guard verdict SERVE on the
released snapshot, backend 200, proxy 200. Post-switch, through the
workspace's own flow: proxy `POST /open` → **303** (session
established), and the live server's loaded `model.cinf`, hashed
through its mount namespace, equals the seal-bound hash; its READY
line prints the same hash. The preview was never down outside the
single restart, and the switch script carried an automatic rollback
that was not needed.

**Rollback (exact) — to the v1 wiring (root service, v1 guard):**

```
cp /srv/cordon-one/seal/cordon-one.service.pre-v2.bak \
   /etc/systemd/system/cordon-one.service
cp /srv/cordon-one/seal/seal_guard.sh.pre-v2.bak \
   /srv/cordon-one/seal/seal_guard.sh
systemctl daemon-reload && systemctl restart cordon-one.service
```

plus the permission restorations recorded in
`/srv/cordon-one/seal/pre-v2-permissions.txt`, and
`chown -R root:root /srv/cordon-one/build/one-sandbox` (the v2
ownership change above). The pre-v3 unit (the v1 unit as it stood
immediately before the switch) is also kept at
`/srv/cordon-one/seal/cordon-one.service.pre-v3.bak`. Rollback is
restore-ready: every artefact it restores from exists and is
hash-verified; it was not executed, because the switch passed its
health checks — the record states this rather than claiming a
rollback test that did not happen.

**Label.** With §10's three conditions live and proven, the
INTEGRITY PROTOTYPE label is lifted by the condition Andrei set
(status block, head of this spec), and the lift is flagged to him
explicitly. What remains true and is not claimed otherwise: the
boundary protects the serving path of this preview on this host;
the issuer key's custody is a root filesystem matter; and Seal
attests and enforces — it does not make the sealed model any better
than its measured row (§8) says it is.
