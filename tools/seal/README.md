# Cordon Seal — tools

Spec: `docs/v1/CORDON-SEAL.md`. Concept:
`~/workspace/goals/cordon-artificial-programming-a-g-i/files/CORDON-SEAL-CONCEPT.md`.

- `seal_tool.py` — issuance. Computes the artefact's manifest itself
  (recomputing every payload hash), consults `lineage_registry.json`,
  and issues `canonical` or `experimental` seals. Canonical issuance for
  a non-canonical manifest is refused by the tool; there is no override.
- `seal_engine.py` — load-time enforcement. Verdicts: SERVE (0),
  RESTRICTED (2), REFUSE (3, with a reason code). No valid seal → the
  artefact does not serve as proven.
- `lineage_registry.json` — the recorded lineage truth (canonical /
  experimental / quarantined, with the basis for each entry) plus the
  revocation list.
- `profiles/` — per-checkpoint measured status + guardrail content,
  authored from the measurement record and bound into seals at issuance.
- `seals/` — the issued foundation seals (s131072 canonical,
  s2400 experimental).
- `run_proofs.sh` — the foundation proof run; logs to
  `evidence/foundation-proof.log` (issuance, both serving verdicts, the
  one-byte artefact edit, the one-field seal edit, both canonical
  refusals, the missing-seal refusal).
