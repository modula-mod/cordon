# Cordon — Founding Charter

*From Andrei Milea's Master Specification v0.3 and Engineering Specification
v1.0 draft (December 2026), stored in full under `docs/spec/`. This charter
summarises them; the PDFs govern where they differ.*

## What Cordon is

A proposed **compiled programming language and vertically integrated AI
engineering system**. Its purpose is to create original Cordon-native models,
train them, evaluate them, improve them, optimise them and execute them —
with model, learning objective, dataset policy, training strategy, evaluation
gates and release criteria expressed in **one typed, reproducible system**.

It is **not** a compatibility wrapper for third-party model weights, and not
a Python syntax clone.

## The non-negotiable boundary

The runtime loads **only** native `.cmodel` artifacts produced and validated
by the Cordon toolchain. Cordon does not load GGUF, ONNX, PyTorch or other
external pretrained checkpoints. Open research, mathematical algorithms and
ordinary numerical libraries may inform the implementation without importing
third-party models.

## The north-star objective — stated as a hypothesis

Build models that *eventually* compete with or exceed leading general-purpose
systems in independently measured capability while using dramatically less
training compute, inference energy and memory — frontier-class capability
with a roughly 1 GB on-device footprint as the most ambitious target.

That target is **unproven**. It requires advances in learning algorithms,
architecture, data efficiency and hardware-aware systems. Cordon earns any
such claim only through independent, fair, repeatable measurement.

## Principles

1. **Truth over claims.** Implemented, verified, proposed and imagined are
   always kept distinct. No marketing claim without repeatable evidence.
2. **AI engineering is a language concern** — not a pile of loosely coupled
   libraries. Tensors, differentiation, training, evaluation and governed
   improvement are first-class declarations.
3. **Native lifecycle.** Cordon-defined architectures, Cordon-origin training,
   Cordon evaluations, Cordon-only model execution.
4. **Governed improvement.** The improvement engine may propose and train
   candidates; it may never approve its own release. Human approval,
   independent evaluation, signed promotion, rollback.
5. **No silent anything.** Unsupported constructs fail clearly. Production
   conversations never directly rewrite deployed weights.
6. **Small verifiable missions.** Each phase has acceptance tests; a phase
   is done when its evidence says so, not when its code exists.

## Explicit non-goals for v0.1

A full Python-ecosystem replacement, arbitrary pretrained model imports,
guaranteed frontier intelligence, autonomous production self-modification,
universal hardware support.

## Relationship to the wider work

Cordon sits alongside modula, Moliboo, Nodus and the intelligence doctrine
recorded there: **GAIA produces · AKI proves · AGI governs.** Cordon is the
language and toolchain layer — where models are *authored, trained and
proven* — not a replacement for that doctrine.
