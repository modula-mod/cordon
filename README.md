# Cordon - Artificial Programming | A.G.I

**Cordon** is Andrei Milea's Artificial Programming / A.G.I programme: a
compiled, AI-native programming language and first-party toolchain for
creating original Cordon-native models — expressing a model, its learning
objective, dataset policy, training strategy, evaluation gates and release
criteria in one typed, reproducible system.

> Cordon is a design-and-build programme in progress, not an existing
> frontier system. What is implemented, verified, proposed and imagined is
> kept distinct at all times — see [`STATUS.md`](STATUS.md).

## The boundary

The runtime loads only native `.cmodel` artifacts produced and validated by
the Cordon toolchain. No GGUF, ONNX, PyTorch or other external pretrained
checkpoints — ever (see `docs/adr/ADR-002-native-only-boundary.md`).

## Where things stand

- **Phase A (specification)** — foundations laid: charter, language v0.1,
  roadmap, ADRs, full spec map.
- **Phase B (minimal compiler)** — ✅ v0.1 works: lexer, parser, checker,
  CLI and reference interpreter. Hello world and a deterministic numerical
  kernel compile and run; 17 tests pass.
- **Next** — Phase C: differentiable tensors (shapes, matmul, autograd,
  AdamW, gradient checks).

Full detail: [`docs/ROADMAP.md`](docs/ROADMAP.md) ·
[`docs/CHARTER.md`](docs/CHARTER.md) · [`docs/LANGUAGE.md`](docs/LANGUAGE.md) ·
[`docs/SPEC-MAP.md`](docs/SPEC-MAP.md)

## Try it

```sh
./cordon check examples/tiny_lm.cor     # validates the model/train/evaluate declarations
./cordon run   examples/hello.cor       # Hello from Cordon.
./cordon run   examples/numeric_kernel.cor
python3 -m unittest discover -s tests   # the Phase B test suite
```

## Layout

```text
compiler/   lexer, parser, AST, checker, interpreter (Phase B)
tools/      the cordon CLI
examples/   hello.cor · numeric_kernel.cor · tiny_lm.cor
tests/      conformance tests for the compiler
docs/       charter, roadmap, language spec, spec map, ADRs, source specs
```

---

*Part of the wider work around modula, Moliboo, and personal intelligence —
GAIA produces · AKI proves · AGI governs.*
