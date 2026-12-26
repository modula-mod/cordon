# Cordon — Status

*Updated 2026-12-26. This file separates what is implemented, verified,
proposed and imagined — the charter's truth-over-claims rule, applied to
ourselves.*

## Implemented and verified (2026-12-26)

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

Tensor execution and autodiff (Phase C), tokenizer + tiny transformer
training (Phase D), accelerator backend and quantisation (Phase E),
governed improvement engine (Phase F), the `.cmodel` format, native
code generation (LLVM), REPL / formatter / LSP.

## Imagined (long-term research hypotheses, not claims)

Frontier-class capability at a fraction of current training compute,
inference energy and memory; a roughly 1 GB total on-device footprint for a
frontier-class model. These are the programme's north star. They will be
believed when independent, fair, repeatable measurement says so — and not
one day before.
