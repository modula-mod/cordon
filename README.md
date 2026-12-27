# Cordon - Artificial Programming | A.G.I

**Cordon** is Andrei Milea's Artificial Programming / A.G.I programme: a
compiled, AI-native programming language and first-party toolchain for
creating original Cordon-native models — expressing a model, its learning
objective, dataset policy, training strategy, evaluation gates and release
criteria in one typed, reproducible system.

> **Cordon is written in Cordon.** The compiler (`compiler/cordon.cor`)
> is a Cordon program that compiles itself to a native binary — the
> stage2/stage3 fixpoint is verified. The only other code in this repo
> is the small frozen bootstrap seed that lit the first build
> (`bootstrap/seed.cpp`, see `docs/BOOTSTRAP.md`). No Python, no Java,
> no frameworks.

> Cordon is a design-and-build programme in progress, not an existing
> frontier system. What is implemented, verified, proposed and imagined
> is kept distinct at all times — see [`STATUS.md`](STATUS.md).

## The boundary

The runtime loads only native `.cmodel` artifacts produced and validated
by the Cordon toolchain. No GGUF, ONNX, PyTorch or other external
pretrained checkpoints — ever (see `docs/adr/ADR-002-native-only-boundary.md`).

## Build it (from nothing)

```sh
sh bootstrap/build.sh     # seed -> stage1 -> stage2 -> stage3, fixpoint verified
./build/cordon version    # cordon 1.10.0 (self-hosted - written in Cordon)
./build/cordon check examples/tiny_lm.cor
./build/cordon run examples/hello.cor
./build/cordon run examples/numeric_kernel.cor
./build/cordon run runtime/tensor.cor examples/tensor_kernel.cor
./build/cordon run runtime/tensor.cor tests/tensor_proofs.cor
sh tests/run_tests.sh     # the full conformance suite (122 tests)
```

Requires only a C++20 compiler (g++ or clang++).

## Where things stand

- **Phase A (specification)** — foundations laid: charter, language spec,
  roadmap, ADRs, full spec map.
- **Phase B (minimal compiler)** — ✅ and **self-hosted**: the compiler
  is written in Cordon, compiles `.cor` to native binaries, and compiles
  itself (fixpoint byte-identical). Hello world and the deterministic
  numeric kernel run natively; AI declarations are checked, and since
  Phase D they execute through the dedicated `cordon train` command
  (`cordon build` still refuses them — building is not training).
- **Phase C (differentiable tensors)** — ✅ **in Cordon**:
  `runtime/tensor.cor` (autograd tape, broadcasting, matmul, SGD +
  AdamW), with its acceptance proofs re-run in Cordon — gradient checks
  vs finite differences, both regressions, XOR.
- **Phase D (tiny LLM)** — ✅ **in Cordon**: `runtime/lm.cor` (BPE
  tokenizer, decoder-only transformer), `cordon train` wiring the
  `model`/`train` declarations to a real loop, `.cmodel` checkpoints
  with bit-identical resume, held-out loss 6.44 → 2.73.
- **Phase E (optimisation)** — ✅ fused kernel bit-equal to unfused at
  1/3 the tape nodes, int8 quantisation inside its error bound, per-op
  profiler. (No accelerator backend yet — not claimed.)
- **Phase F (governed improvement)** — ✅ `tools/govern.cor`:
  promotion blocked without a named human approver, regressions
  blocked even with one, rollback built in. The engine cannot approve
  its own release.
- **Toolchain 1.10.0** — all six phases carry acceptance evidence;
  conformance suite from a clean build, including audit, `.c1000`,
  Foundation and Essence. The f32 language model
  (~1.8x faster training at medium scale, half the memory; the
  lifecycle trains in f32 by default) and distillation with essence
  proofs (`cordon distil` — a smaller student must prove, on the
  frozen protocol, that it kept the teacher's essence). The lifecycle
  construct (governed improvement as a language declaration),
  toolchain-enforced dataset isolation, checkpoint provenance,
  signed governance (HMAC + hash chain), frozen evaluation protocol
  (~2× the f64 speed, half the memory; f32 now truly lowers to
  C++ float), a 12-book / 11 MB public-domain dataset library,
  speed pack, int4 checkpoints (109× smaller than text), and an
  autonomous learner (`tools/learn_forever.cor`) that feeds itself
  public-domain books and trains under the promotion gate. Compression pass:
  binary .cmodel v2 (2.5× smaller, lossless), int8 checkpoint storage
  (57× smaller, held-out drift +0.0016), tied embeddings (−22.7%
  parameters), -O2 codegen. Inference pass: `cordon infer` with a
  KV cache (4.1× faster generation, bit-identical output), int8
  inference token-identical to f64, and a parallel CPU matmul backend
  (~10×, bit-identical).

Full detail: [`docs/ROADMAP.md`](docs/ROADMAP.md) ·
[`docs/BOOTSTRAP.md`](docs/BOOTSTRAP.md) ·
[`docs/CHARTER.md`](docs/CHARTER.md) · [`docs/LANGUAGE.md`](docs/LANGUAGE.md) ·
[`docs/SPEC-MAP.md`](docs/SPEC-MAP.md)

## Layout

```text
compiler/   cordon.cor — the compiler (incl. train / distil / gate / lifecycle), in Cordon
runtime/    tensor.cor · tensor32.cor · lm.cor · lm32.cor · packed.cor · packedvq.cor · media.cor · c1000.cor
foundation/ Cordon Foundation — multimodal backbone, skill keys, synth engine
essence/    Cordon Essence — distillation and capability certification
core/       Constitution institutions (GAIA, AKI, Governor, Nodus, MAR, Ledger, …)
tools/      govern.cor and the rest of the first-party toolchain, in Cordon
bootstrap/  seed.cpp (frozen bootstrap transpiler) + build.sh
examples/   hello.cor · numeric_kernel.cor · tensor_kernel.cor · tiny_lm.cor · lm_train.cor · …
tests/      conformance suite (shell + the Cordon compiler itself)
datasets/   prepared corpora and the frozen evalproto-1 eval sets
docs/       charter, roadmap, bootstrap, language spec, spec map, ADRs, source specs
```

---

*Part of the wider work around modula, Moliboo, and personal intelligence —
GAIA produces · AKI proves · AGI governs.*
