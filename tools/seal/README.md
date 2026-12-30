# Cordon Seal — tools

Spec: `docs/v1/CORDON-SEAL.md`. Concept:
`~/workspace/goals/cordon-artificial-programming-a-g-i/files/CORDON-SEAL-CONCEPT.md`.

**Status: INTEGRITY PROTOTYPE label LIFTED 2026-12-30 00:28 UTC** —
Andrei's v1 conditions (signing §7, enforcement §11) were met on
2026-12-29, but he reinstated the label at 00:06 because the preview
ran as root and could technically reach the issuer key. His v2
conditions — dedicated unprivileged serving account, verified
inability to read/replace trust material, loaded bytes bound to the
verified seal — are live and proven (spec §10, §12). The lift is
recorded in the spec's status block and flagged to Andrei explicitly.

- `seal_tool.py` — issuance (operator context only). Computes the
  artefact's manifest itself (recomputing every payload hash), consults
  `lineage_registry.json`, and issues `canonical` or `experimental`
  seals in format `cordon-seal/2`, each carrying an Ed25519 issuer
  signature over the canonical form of its body. Canonical issuance for
  a non-canonical manifest is refused by the tool; there is no override.
  The tool reads the issuer private key from a root-only path outside
  the repo and the serving tree (default
  `/root/.cordon-seal/issuer-ed25519.private.pem`, mode 0600) and
  refuses a key file with looser permissions. The private key is never
  copied into the repo, a seal, or the serving path.
- `seal_engine.py` — load-time enforcement. Verifies the seal's hash
  binding, then the Ed25519 signature against the verification keys
  **pinned in the engine** (`TRUSTED_KEYS`), then the artefact hashes,
  revocation lists and registry status. Verdicts: SERVE (0), RESTRICTED
  (2), REFUSE (3, with a reason code — including `SIGNATURE_MISSING`,
  `SIGNATURE_INVALID`, `SIGNATURE_UNTRUSTED_KEY`, `KEY_REVOKED`).
  Unsigned `cordon-seal/1` seals are refused: they are integrity
  records, not authority. The engine has no signing capability.
- `lineage_registry.json` — the recorded lineage truth (canonical /
  experimental / quarantined, with the basis for each entry) plus the
  revocation lists (`revoked_seal_ids`, `revoked_key_ids`).
- `profiles/` — per-checkpoint measured status + guardrail content,
  authored from the measurement record and bound into seals at issuance.
- `seals/` — the issued seals (signed `cordon-seal/2`: s131072
  canonical, s2400 experimental, s90163 canonical).
- `run_proofs.sh` — the foundation (v1) proof run; log at
  `evidence/foundation-proof.log`.
- `serve_guard.sh` — the serving guard (v3, verify-then-load) wired
  into the preview's `cordon-one.service` as its `ExecStart` (spec
  §§11–12): running as the dedicated `cordon-serve` account, it
  locates the released snapshot by the seal's manifest hash, verifies
  THE SNAPSHOT with the engine, and starts the server only on a SERVE
  verdict, with the snapshot bind-mounted read-only over the load
  path; the installed copy lives at
  `/srv/cordon-one/seal/seal_guard.sh` and carries the exact rollback
  in its header.
- `release_snapshot.sh` — the release process (OPERATOR / ROOT SIDE
  ONLY): verifies the source artefact, publishes the immutable,
  content-addressed snapshot at
  `/srv/cordon-one/verified/<manifest_sha256>` (root-owned,
  read-only), and verifies the frozen copy. The serving path never
  creates snapshots (spec §12).
- `seal-unshare.apparmor` — the single scoped AppArmor profile for
  the dedicated launcher copy (`/srv/cordon-one/seal/bin/unshare`),
  carrying the `userns` grant for that path only; the global
  unprivileged-userns restriction is untouched. Independently
  audited: `evidence/launcher-profile-audit.md`.
- v2 evidence (`evidence/v2-*`): the negative-verification suite,
  the swap-between-verify-and-load test, the full rehearsal, and the
  switch transcript.
- `run_proofs2.sh` — the signed (v1) proof run: signed issuance and
  verdicts, the three foundation tamper cases, the consistent
  body+digest rewrite attack, untrusted-key forgeries, the unsigned-seal
  refusal, and the key-revocation exercise; log at
  `evidence/signed-proof.log`.
