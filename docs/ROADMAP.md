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

## Phase B — Minimal compiler ✅ v0.1 (2026-12-26)

Lexer, parser, AST, name resolution, scalar type checker, CLI, diagnostics,
test harness, tree-walking interpreter for the scalar subset.

- **Acceptance (spec): compile hello world and deterministic numerical
  kernels.** ✅ Proven: `examples/hello.cor` runs; `examples/numeric_kernel.cor`
  prints dot = 32.0 and sqrt(2) ≈ 1.414213562373095, identically across runs;
  17 unit tests pass (`tests/`).
- Known v0.1 limits (honest list): no tensor execution yet (Phase C), no
  native code generation — the interpreter is the reference executor; block
  scoping in the checker is conservative; `train`/`improve` declarations are
  checked, never executed (explicit diagnostic, Phase D).

## Phase C — Differentiable tensors ✅ v0.2 (2026-12-26)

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
