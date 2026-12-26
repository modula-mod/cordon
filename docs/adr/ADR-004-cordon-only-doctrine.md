# ADR-004 — The Cordon-Only Doctrine (Native Evolution & Essence Architecture)

Status: ACCEPTED (Andrei, 2026-12-26). Source of truth:
`docs/spec/Cordon_Native_Evolution_and_Essence_Architecture.pdf`
(Architecture extension v1.0, 16 pp). The PDF's clauses C-001..C-007
are release-blocking requirements for all future Cordon work.

## The doctrine, in one paragraph

Every component carrying out Cordon's language, intelligence,
training, evaluation, optimisation, governance or inference functions
MUST be authored in Cordon. No foreign-language implementation may
substitute for a missing Cordon feature; a missing primitive becomes
a Cordon language or runtime feature. Machine code and instruction
streams emitted by the Cordon compiler are permissible outputs.
Models originate only from Cordon-native definitions and training.

## Compliance inventory (mission C-01) — honest state, 2026-12-26

CONFORMING today:
- All intelligence implementation (compiler, tensor runtimes, LM,
  training, distillation, governance, lifecycle, dataset tool,
  learner) is authored in Cordon (.cor). Zero Python in the repo.
- All models are Cordon-native in origin; the runtime loads only
  .cmodel artifacts. No imported weights, no external frameworks.
- Governance, evaluation and provenance are Cordon-authored.

MIGRATION BLOCKERS (inventoried, NOT approved exceptions — each has
a migration path and an owner release):
1. `bootstrap/seed.cpp` — the frozen C++ bootstrap transpiler.
   Path: shrink to audit-only as the compiler gains direct native
   code generation (Accelerate track, spec section 13 / mission
   C-11); retire from the trusted path once a Cordon-authored
   bootstrap chain exists. Until then, strict compliance must not
   be claimed.
2. C++ code generation — the compiler currently emits C++ and
   invokes a C++20 toolchain. Generated C++ is a foreign-language
   intermediate, not a permissible output under C-007. Path:
   direct native code emission (machine code / object files) from
   the Cordon compiler, CPU first (the reference implementation),
   GPU feasibility in parallel (C-11). Target: v2.1 Accelerate,
   feasibility begins during v1.9/v2.0.
3. Shell orchestration — `tests/run_tests.sh` and
   `tools/halving-loop.sh` are shell. C-005 requires tests, gates
   and orchestration to be Cordon-authored. Path: the lifecycle
   construct already orchestrates natively; port the halving loop
   to a Cordon tool (v1.9) and the conformance suite to a
   Cordon-authored runner (v2.0). The compliance gate (below) is
   Cordon-authored from day one.
4. Demo surface — `chat_server.py` (the cordon.modula.digital demo
   front-end) is Python. It performs no intelligence function (all
   inference runs through the Cordon binary), but it is recorded
   here as a boundary item to replace with a Cordon-served front
   end or retire; it must never grow intelligence responsibilities.

## Enforcement (mission C-02)

`tools/compliance.cor` — a Cordon-authored audit that inventories
the tree and fails the release on any NEW foreign implementation:
any .py file; any foreign source (.cpp/.c/.h/.rs/.js/.ts/.go/.java)
outside the single inventoried seed; any foreign model artifact
(.gguf/.onnx/.pt/.pth/.safetensors/.bin weights not produced by the
toolchain). The inventoried blockers above are reported as
BLOCKERS with their migration targets — visible every release,
shrinking over time, never silent. Wired into the conformance
suite as a release-blocking test from v1.8.0.

## Refinements this document makes to running work

- Essence (spec section 08) is a multivariate Pareto process, not a
  command to halve every model; expert pruning requires ablation
  and rare-domain evidence — utilisation alone never retires an
  expert. The halving loop's essence-proof gate already measures
  retention; utilisation reports are telemetry, not verdicts.
- Learning from validation (spec section 11): reweighting applies
  only to training/development material; frozen-evaluation items and
  item-level feedback never enter training; frozen scores are
  consulted sparingly (adaptive overfitting is a named risk). The
  v1.8 focus mechanism is built to exactly this rule.
- The running dense generation-0 experiment is preserved as the
  baseline (spec section 01); new architectures compare against it
  under identical splits, budgets and protocol.
- Roadmap v1.8..v3.0 adopted as written in spec section 13;
  docs/ROADMAP.md carries the mapping.
