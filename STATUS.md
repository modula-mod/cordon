# Cordon — Status

*Updated 2026-12-26, after the self-hosting rewrite (ADR-003). This file
separates what is implemented, verified, proposed and imagined — the
charter's truth-over-claims rule, applied to ourselves.*

## Implemented and verified — self-hosting (2026-12-26)

- **The Cordon compiler is written in Cordon** — `compiler/cordon.cor`
  (2,031 lines): lexer, parser, checker, C++ code generator, CLI
  (`check` / `build` / `run` / `version`). It compiles `.cor` programs
  to native binaries.
- **Fixpoint proven** — stage2 and stage3 generated C++ are
  byte-identical (sha256 `d964bf3d…613e0`, 2026-12-26). Cordon compiles
  itself; the bootstrap seed is out of the trusted path.
- **Zero Python** — every `.py` file from the first implementation was
  deleted (Andrei's ruling: Cordon is not Python). The only non-Cordon
  code in the repo is the frozen bootstrap seed, `bootstrap/seed.cpp`.
- **Conformance suite** — `tests/run_tests.sh`: bootstrap + fixpoint,
  5 positive checks (including the compiler checking its own source),
  exact native outputs for hello and the numeric kernel, 6 negative
  programs rejected with the right diagnostics, and `build` refusing
  `train` declarations while naming Phase D.

## Implemented and verified — Phases A+B (2026-12-26)

- **Repository** — `modula-mod/cordon`, private, founded 2026-12-26.
- **Phase A foundations** — charter, roadmap with acceptance gates,
  language spec, 100-section spec map, ADRs, both founding
  specifications under `docs/spec/`.
- **Phase B semantics** — the language rules the Python prototype proved
  (scalar language, AI-declaration checking, honest Phase D refusal)
  were carried into the Cordon-written compiler and re-proven there.

## Formerly proven, currently absent — read this plainly

- **Phase C tensors** — the differentiable tensor runtime, autograd,
  AdamW and the gradient/XOR proofs existed in the deleted Python
  implementation and passed their acceptance gate there. They are **not
  in the repository today**. They return as `runtime/tensor.cor`,
  written in Cordon on the self-hosted compiler — the next slice.
  `examples/tensor_kernel.cor` is a checked specification of that
  surface, not a runnable program, and says so in its header.

## Proposed (specified, not implemented)

Tokenizer + tiny transformer training wired to the `train` declaration
(Phase D), the `.cmodel` format and checkpoint lineage (Phase D),
accelerator backend and quantisation (Phase E), governed improvement
engine (Phase F), a native (non-C++) code generation backend, static
tensor shape checking, REPL / formatter / LSP.

## Imagined (long-term research hypotheses, not claims)

Frontier-class capability at a fraction of current training compute,
inference energy and memory; a roughly 1 GB total on-device footprint
for a frontier-class model. These are the programme's north star. They
will be believed when independent, fair, repeatable measurement says
so — and not one day before.
