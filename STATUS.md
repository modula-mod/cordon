# Cordon — Status

*Updated 2026-12-26. This file separates what is implemented, verified,
proposed and imagined — the charter's truth-over-claims rule, applied to
ourselves.*

## Implemented and verified — Phase C (2026-12-26)

- **Differentiable tensor runtime** (`runtime/tensor.py`) — tensors with
  shapes, broadcasting, 2-D matmul, reductions, relu/tanh/sigmoid/exp/log,
  reverse-mode autograd, and per-tensor memory accounting (numel/nbytes).
- **Optimizers** (`runtime/optim.py`) — SGD (momentum, weight decay) and
  AdamW (decoupled weight decay).
- **Acceptance evidence** — analytic gradients match finite differences
  (tol 1e-4) across five op groups; AdamW learns y=3x+2 from scratch;
  a 2-8-1 MLP learns XOR from random init. 30/30 tests pass.
- **Language integration** — array literals + tensor builtins in `.cor`;
  `examples/tensor_kernel.cor` computes A@B = [[19,22],[43,50]] exactly.

## Implemented and verified — Phases A+B (2026-12-26)

- **Repository** — `modula-mod/cordon`, private, founded 2026-12-26.
- **Phase A foundations** — charter, roadmap with acceptance gates,
  language v0.1 spec, 100-section spec map, ADR-001/002, both founding
  specifications stored under `docs/spec/`.
- **Phase B compiler v0.1** — lexer, parser, AST, checker, CLI
  (`check` / `run` / `tokens` / `version`) and a tree-walking reference
  interpreter for the scalar subset. Stdlib-only Python host (ADR-001).
- **Evidence** — 17 unit tests pass. `examples/hello.cor` runs.
  `examples/numeric_kernel.cor` deterministically prints `dot = 32.0` and
  `sqrt2 ~ 1.414213562373095` across repeated runs.
  `examples/tiny_lm.cor` passes all checks; executing its `train` block is
  refused with an explicit Phase D diagnostic — nothing is faked.

## Proposed (specified, not implemented)

Tokenizer + tiny transformer training wired to the `train` declaration
(Phase D), the `.cmodel` format and checkpoint lineage (Phase D),
accelerator backend and quantisation (Phase E), governed improvement
engine (Phase F), native code generation (LLVM), static tensor shape
checking in the checker, language-level `backward`, REPL / formatter / LSP.

## Imagined (long-term research hypotheses, not claims)

Frontier-class capability at a fraction of current training compute,
inference energy and memory; a roughly 1 GB total on-device footprint for a
frontier-class model. These are the programme's north star. They will be
believed when independent, fair, repeatable measurement says so — and not
one day before.
