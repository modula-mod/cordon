# CORDON-ESSENCE-20T — Research Programme Charter

Opened by Andrei Milea, 2026-12-26. A long-term research programme,
**not a marketing claim and not a capability statement**. Nothing in
this document asserts that Cordon today exposes 20T-parameter-class
capability at any footprint.

## Objective

Find a way for Cordon to expose the intelligence capacity of a
20-trillion-parameter architecture while approaching a strict 1 GB
footprint — 99.99% compression relative to 4-bit weights.

## The arithmetic that bounds the programme

- 20T parameters at 4 bits = 10 TB. 1 GB is a 10,000x reduction:
  an average of 0.0004 bits per original parameter.
- Arbitrary independent weights **cannot** be retained at that
  ratio; this is information theory, not engineering pessimism.
- Therefore the programme never claims parameter retention. The
  only legitimate claim form is **measured capability retention on
  independent task suites** at a stated physical footprint. Any
  "20T-equivalent" wording without that measurement is prohibited
  by the programme's own evidence rules.

## Three research tracks (run in parallel)

1. **Generative parameter compression** — a small native generator
   constructs specialised weight blocks on demand; shared tensor
   dictionaries, low-rank factorisation, structured sparsity,
   recurring patterns, parameter sharing. Independently learned
   parameters are always counted separately from regenerated or
   repeated logical parameters. Goal: learn a compressed
   representation of a larger model's useful *capabilities*, not a
   copy of its weights.
2. **Virtual intelligence architecture** — a distributed
   Cordon-native specialist/expert pool of content-addressed
   chunks. The local runtime fetches, verifies (hash), decompresses
   and activates only the chunks a problem needs: bounded caching,
   predictive prefetching, expert routing, packed inference,
   resource-aware scheduling. Local execution, streaming weights
   and remote specialist execution are compared with storage, peak
   RAM, bandwidth, latency and energy measured separately.
3. **Intelligence outside model weights** — Nodus-backed verified
   knowledge retrieval, so facts live in governed memory rather
   than parameters. GAIA produces candidate knowledge; AKI
   independently validates it; the AGI Governor controls
   promotion, authority and resource budgets. Learning proceeds
   through verified memory and governed model updates without
   contaminating frozen evaluation sets. Cordon is the father:
   Moliboos inherit its native core, develop individual knowledge
   and personalities, keep their private memories their own, and
   consult the father when they cannot solve something alone.

## Three metric families (never conflated)

- **Physical:** actual stored bytes; active RAM; peak memory —
  including weights, KV cache and runtime.
- **Parametric:** unique learned parameters; virtual/generated
  parameters; active parameters per token; external storage.
- **Intelligence:** independently measured reasoning, coding,
  conversation, factual accuracy, multilingual capability and
  personal assistance. Intelligence is never calculated from
  parameter count.

## Evidence gates

- Every evaluation binds the exact immutable artifact, data,
  protocol and evaluator. Re-evaluation is mandatory after
  retraining, pruning or quantisation. Failed or non-finite
  results retain the last certified generation. (First defect
  fixed at programme opening: govern v3 byte-binding + the
  `cordon gate` acceptance gate, v1.8.0.)
- Scale increases only after AKI establishes that the approach
  preserves capabilities at the current scale.
- The deliverable is a **reproducible compression curve** from
  small models towards larger ones — not an immediate attempt to
  train 20T parameters.

## First engineering milestone

Control: the existing verified dense Cordon model. Build a tiny
Cordon-native experimental system — shared core, several
specialist blocks, a native knowledge database — under a strict
memory budget, and compare it against an equivalent dense model
at matched quality and compute. Required demonstrations:

- chunks really load and unload (telemetry, not assertion);
- packed weights never inflate into a hidden f64 model;
- the system remains usable when a chunk, or the father, is
  unavailable (graceful degradation).

## References studied (design only — no weights, code or frameworks imported)

`docs/research/references-digest.md`: HyperNetworks (Ha et al.
2016), DeepSeek-V3 sparse MoE (2024), FlexGen (Sheng et al. 2023),
RETRO (Borgeaud et al. 2022). Strongest external evidence for the
programme's thesis: RETRO matched models ~25x its parameter count
by moving knowledge into retrieval. Hardest limit: stacked
compression taxes compound — hence the dense-control,
one-mechanism-at-a-time method.

## Status

Programme opened 2026-12-26. Foundation pieces already in the
toolchain: MoE with routing telemetry (v1.8), distillation with
essence proofs (v1.7), hash-bound governance (govern v3, v1.8),
verified frozen evaluation (evalproto-1). First milestone not yet
built. No capability claims made or implied.
