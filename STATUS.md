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
- **Conformance suite** — `tests/run_tests.sh` (17 tests): bootstrap +
  fixpoint, positive checks (including the compiler checking its own
  source), exact native outputs for hello and the numeric kernel,
  6 negative programs rejected with the right diagnostics, `build`
  refusing `train` declarations while naming Phase D, the tensor
  kernel's exact output, and the Phase C proof program.

## Implemented and verified — Phases A+B (2026-12-26)

- **Repository** — `modula-mod/cordon`, private, founded 2026-12-26.
- **Phase A foundations** — charter, roadmap with acceptance gates,
  language spec, 100-section spec map, ADRs, both founding
  specifications under `docs/spec/`.
- **Phase B semantics** — the language rules the Python prototype proved
  (scalar language, AI-declaration checking, honest Phase D refusal)
  were carried into the Cordon-written compiler and re-proven there.

## Implemented and verified — Phases D, E, F in Cordon (2026-12-26) — v1.0

- **Phase D (tiny LLM)** — `runtime/lm.cor`: BPE tokenizer (roundtrip
  exact), decoder-only transformer, `cordon train` wiring the
  `model`/`train` declarations to a real loop, `.cmodel` checkpoints
  with bit-identical resume (proven: 80+resume+80 == uninterrupted 160,
  same loss to the last digit, same generated text). Held-out loss
  6.44 → 2.73 over 200 steps on the test corpus.
- **Phase E (optimisation)** — fused linear+relu kernel bit-equal to
  the unfused ops at 1/3 the tape nodes; int8 quantisation inside its
  error bound at 8× less value memory; per-op profiler. No accelerator
  backend or mixed precision yet — not claimed.
- **Phase F (governed improvement)** — `tools/govern.cor`: registry +
  evaluator; promotion blocked without a named human approver,
  regressions blocked even with one, rollback restores the previous
  promoted checkpoint. Signed lineage not yet implemented.
- Toolchain is now **1.0.0**; conformance suite **25/25** from a clean
  build, self-hosting fixpoint intact. The compiler program is the
  merge of `compiler/cordon.cor` + `runtime/tensor.cor` +
  `runtime/lm.cor`.

## Implemented and verified — Phase C in Cordon (2026-12-26)

- **Tensor runtime written in Cordon** — `runtime/tensor.cor`: tensors
  as handles into a global autograd tape, broadcasting, 2-D matmul,
  reductions, unary ops, transpose/reshape, reverse-mode autograd,
  seeded RNG, SGD + AdamW. Linked into programs by multi-file
  compilation (`cordon run runtime/tensor.cor program.cor`).
- **Acceptance re-proven in Cordon** — `tests/tensor_proofs.cor`:
  gradients vs finite differences (max err ~1e-10, three checks),
  AdamW learns y = 3x + 2, SGD learns y = 2x, 2-8-1 tanh MLP learns
  XOR. (Toolchain was 0.4.0 at this step; suite then 17/17.)
- Language additions the runtime required: `global` declarations,
  `var` mutable-reference parameters, multi-file programs, `pow`/`cos`/
  `sin`/`ln` builtins.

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
