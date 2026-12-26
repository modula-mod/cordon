# Cordon — Roadmap and Acceptance Gates

*From Master Specification §18 and Engineering Specification ch.19
(§091–§095). A phase is complete only when its acceptance evidence exists.*

## Phase A — Specification ✅ (foundations laid 2026-12-26)

Grammar, type system, ownership, tensor shapes, effects, model format, data
contracts, threat model — as candidate specifications.

- Deliverables: charter (`docs/CHARTER.md`), language v0.1 (`docs/LANGUAGE.md`),
  100-section map (`docs/SPEC-MAP.md`), ADRs (`docs/adr/`), both source specs
  (`docs/spec/`).
- Remaining in Phase A: tensor/shape type design in depth (ch.04), ownership
  and effects design (ch.04 §017–§020), `.cmodel` format design (ch.16),
  threat model (ch.17 §081). These are design documents, written before the
  phases that implement them.

## Phase B — Minimal compiler ✅ v0.3, SELF-HOSTED (2026-12-26)

Lexer, parser, AST, name resolution, scalar type checker, CLI, diagnostics,
test harness — and, per Andrei's decision (ADR-003), the compiler is
**written in Cordon** and compiles `.cor` to native binaries via C++.

- History: v0.1/v0.2 were a Python prototype (Matei's ADR-001). Andrei
  rejected it — "Cordon is not Python" — and chose a rewrite in Cordon
  itself over the C++/Rust/C options offered. All Python was deleted.
- **Acceptance (spec): compile hello world and deterministic numerical
  kernels.** ✅ Re-proven on the self-hosted compiler: `hello.cor` and
  `numeric_kernel.cor` compile to native binaries and print exactly
  `dot = 32.0` / `sqrt2 ~ 1.414213562373095`; the conformance suite
  (`tests/run_tests.sh`) passes, including the **fixpoint proof**:
  stage2 and stage3 generated C++ byte-identical.
- Known v0.3 limits: code generation targets C++ (a native backend is
  later work); the supported language is the Cordon-S subset plus the
  scalar language (`docs/BOOTSTRAP.md`); `train`/`improve` declarations
  are checked, never executed (explicit diagnostic, Phase D).

## Phase C — Differentiable tensors ✅ v0.4, IN CORDON (2026-12-26)

The tensor runtime is `runtime/tensor.cor`, written in Cordon on the
self-hosted compiler: tensors as handles into a global autograd tape,
broadcasting, 2-D matmul, reductions, relu/tanh/sigmoid/exp/log/pow,
transpose/reshape, reverse-mode autograd, seeded RNG, SGD and AdamW.
The language grew what the runtime needed: `global` declarations,
`var` (mutable-reference) parameters, and multi-file programs.

- **Acceptance, re-proven in Cordon** (`tests/tensor_proofs.cor`, run by
  `tests/run_tests.sh`): analytic gradients match finite differences
  (max err ~1e-10) for mul/sum, matmul+tanh, and broadcasting; AdamW
  learns y = 3x + 2 (w = 2.9999, b = 2.0002); SGD learns y = 2x; a 2-8-1
  tanh MLP learns XOR (outputs ≈ 0, 1, 1, 0); `tensor_kernel.cor` runs
  on the runtime with exact output. **17/17 conformance tests pass.**
- Known v0.4 limits: matmul is 2-D only; tensor shapes are
  runtime-validated, not yet statically checked; the tape grows during
  training loops (no tape freeing yet); `tdata` supports ranks 0–2.

## Phase C — Differentiable tensors ✅ v0.2 (2026-12-26, Python prototype — deleted)

Tensor type with static/symbolic shapes, matmul, reductions, reverse-mode
autograd, AdamW, memory accounting.

- **Acceptance: gradient checks against independent reference calculations.**
  ✅ Proven: analytic gradients match finite differences (tol 1e-4) for
  add/mul, matmul+tanh, broadcasting, div/log, reshape/transpose
  (`tests/test_tensor.py`). Python is used only as the *host/test oracle*,
  never as a production dependency of a Cordon model (Master Spec §03).
- Also proven by training, not just gradients: AdamW learns a linear
  regression from scratch (w→3, b→2 within 0.05), SGD likewise, and a
  2-8-1 tanh MLP learns XOR from random init (all four outputs correct).
- Language integration: array literals and tensor builtins (`tensor`,
  `matmul`, `relu`, `tsum`, `tmean`, `shape`, `tdata`) make tensors
  first-class values in `.cor` programs — `examples/tensor_kernel.cor`.
- Known v0.2 limits: matmul is 2-D; tensor shapes are validated at runtime,
  not yet by the static checker; language-level `backward` is not exposed
  yet — training loops live in the runtime until Phase D wires the `train`
  declaration to them.

## Phase D — Tiny LLM ⬜

First-party tokenizer, transformer blocks, training loop, checkpoints,
autoregressive generation.

- Acceptance: measurable decreasing held-out loss; reproducible checkpoint
  resume (optimizer moments + RNG state).

## Phase E — Optimisation ⬜

One accelerator backend, fused kernels, mixed precision, profiler,
quantisation.

- Acceptance: speed and memory gains **at matched model quality**.

## Phase F — Governed improvement ⬜

Experiment registry, evaluator, native `improve` declarations, promotion
approval, signed lineage, rollback.

- Acceptance: candidate promotion is *blocked* on regression and on missing
  human approval — the block is the feature.

## First ten deliverables (Master Spec §20)

1. Language charter ✅ · 2. Syntax specification ✅ (v0.1) · 3. Tensor/shape
type design ⬜ (Phase A remainder) · 4. Ownership and effects ⬜ ·
5. Lexer/parser ✅ · 6. CPU compiler ◐ (interpreter reference executor;
native codegen later) · 7. Differentiable tensor library ✅ Phase C ·
8. AdamW training loop ◐ (optimizer proven on regression/XOR; the language
`train` loop is Phase D) · 9. Native checkpoint format ⬜ Phase D ·
10. Tiny transformer end-to-end benchmark ⬜ Phase D.
