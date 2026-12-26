# ADR-002 — The native-only model boundary is architectural, not cosmetic

**Status:** accepted, 2026-12-26 (from Master Spec thesis + §16, Engineering
Spec §003, §080)

## Decision

The Cordon runtime — when it exists (Phase D) — will load **only** `.cmodel`
artifacts produced and validated by the Cordon toolchain. It will not load
GGUF, ONNX, PyTorch or any other external pretrained checkpoint format, and
no import path for third-party weights will be built, even "temporarily".

## Reasoning

- Provenance is the product: a model is Cordon-native because its
  architecture and weights originate in approved Cordon workflows, not
  because a familiar transformer was renamed (Master Spec §10).
- A compatibility loader would silently become the main road, and the
  native training lifecycle (Phases C–D) would never be forced into
  existence.
- File extensions and manifests alone cannot *prove* from-scratch origin;
  the stronger guarantee (trusted training attestation, immutable lineage,
  controlled checkpoint issuance) is designed in ch.16 §077–§078 and lands
  with the format in Phase D. Until then we claim the policy, not the proof.

## Allowed

Open research, published mathematics, and ordinary numerical libraries may
inform the implementation. Importing text/CSV/Parquet *data* is allowed
(data governance: ch.12/§046–§050). Python as a development-time test
oracle is allowed (ADR-001). None of these import a pretrained model.
