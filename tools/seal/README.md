# Cordon Seal — tools

Spec: `docs/v1/CORDON-SEAL.md`. Concept:
`~/workspace/goals/cordon-artificial-programming-a-g-i/files/CORDON-SEAL-CONCEPT.md`.

**Status: INTEGRITY PROTOTYPE** — the label comes off only when Ed25519
signing (§7 of the spec) and serving-path enforcement (§11) are both
live and proven. Their status is recorded in §10 of the spec.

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
- `serve_guard.sh` — the serving guard wired into the preview's
  `cordon-one.service` as its `ExecStart` (spec §11): runs the engine
  on every service start and starts the server only on a SERVE verdict;
  the installed copy lives at `/srv/cordon-one/seal/seal_guard.sh` and
  carries the exact rollback in its header.
- `run_proofs2.sh` — the signed (v1) proof run: signed issuance and
  verdicts, the three foundation tamper cases, the consistent
  body+digest rewrite attack, untrusted-key forgeries, the unsigned-seal
  refusal, and the key-revocation exercise; log at
  `evidence/signed-proof.log`.
