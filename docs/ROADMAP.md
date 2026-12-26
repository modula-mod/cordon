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

## Phase D — Tiny LLM ✅ v1.0 (2026-12-26, in Cordon)

`runtime/lm.cor`: byte-level BPE tokenizer trained on the corpus
(64 merges, vocab 320, encode/decode roundtrip exact), a decoder-only
transformer (pre-norm blocks, multi-head causal attention, MLP) on the
tensor runtime, and the compiler's `cordon train` command wiring
`model`/`train` declarations to a real training loop with `.cmodel`
checkpoints (params + AdamW moments + RNG state + tokenizer merges)
and autoregressive generation.

- **Acceptance met** (`tests/run_tests.sh` tests 19–20): held-out loss
  decreases measurably (6.44 → 3.94 over 120 steps on `tests/corpus.txt`;
  6.44 → 2.73 over 200 steps); checkpoint resume is **bit-identical** —
  an 80+resume+80 run reproduces the uninterrupted 160-step run's final
  loss and generated text exactly.
- Honest limits: fixed sequence length per run; the corpus is tiny and
  the model is tiny, so generation is word-shaped, not coherent;
  training is single-threaded CPU (~0.16 s/step at width 32).

## Phase E — Optimisation ✅ v1.0 (2026-12-26, in Cordon)

Fused kernels, quantisation, profiler — in the tensor runtime.
(Accelerator backend and mixed precision remain future work and are
not claimed here.)

- **Acceptance met at matched quality** (`tests/optim_proofs.cor`):
  `tfused_linear_relu` reproduces matmul+bias+relu **exactly** (outputs
  and gradients bit-equal) in 1 tape node instead of 3; int8
  quantisation stays within its scale/2 error bound (measured max err
  0.048 vs bound 0.049) at 8× less memory on values; the profiler
  reports tape nodes per op (`tprofile_report`). Timings are reported
  in training output, never asserted.

## Phase F — Governed improvement ✅ v1.0 (2026-12-26, in Cordon)

`tools/govern.cor`: experiment registry + independent evaluator over
`.cmodel` checkpoints, built on the LM runtime.

- **Acceptance met** (suite, Phase F section): propose only records
  a measured candidate; promotion without a **keyed** approval is
  blocked (v2, 2026-12-26: HMAC-signed, hash-chained records;
  `govern verify` detects tampering; see STATUS v1.5.0). A better
  candidate promotes with keyed approval; a **regression is blocked
  even with approval**; rollback restores the previously promoted
  checkpoint. Ed25519 signatures (verification without a shared
  secret) remain the recorded next step for lineage.

## Long-term direction: lifecycle as a language construct

Continuous improvement should eventually be a first-class construct
of the language rather than a loop of shell commands: dataset
isolation, checkpoint provenance, evaluation policy and publication
authority enforced by the compiler and runtime by construction.
That — a language that makes the whole model-improvement lifecycle
verifiable — is Cordon's distinctive long-term bet. (Direction
recorded 2026-12-26; not yet designed, not claimed.)

## First ten deliverables (Master Spec §20)

1. Language charter ✅ · 2. Syntax specification ✅ (v0.1) · 3. Tensor/shape
type design ⬜ (Phase A remainder) · 4. Ownership and effects ⬜ ·
5. Lexer/parser ✅ · 6. CPU compiler ◐ (interpreter reference executor;
native codegen later) · 7. Differentiable tensor library ✅ Phase C ·
8. AdamW training loop ✅ (`cordon train`) · 9. Native checkpoint format
✅ (.cmodel v1) · 10. Tiny transformer end-to-end benchmark ✅ Phase D.

## Release roadmap v1.8 → v3.0 (Native Evolution & Essence Architecture, s.13)

Adopted 2026-12-26 (ADR-004). Each target passes the native-language
and research gates; release labels are planning targets.

- **v1.8 Sparse — DONE (v1.8.0)**: sampled BPE, MoE top-2, load
  balance, RoPE, telemetry, dense baseline comparison; plus the
  acceptance gate, govern v3 byte-binding, compliance gate.
  Context 256 is available as a declaration (RoPE models); the
  running dense baseline keeps its frozen configuration.
- **v1.9 Learning**: curriculum, replay, verified synthetic data,
  development-only reweighting (focus ships in v1.8; v1.9 makes it
  lifecycle-native), retention tests; halving loop ported to a
  Cordon tool (ADR-004 blocker 3, first half).
- **v2.0 Essence**: MoE-aware distillation at scale, structured
  pruning with ablation evidence, quantisation-aware training,
  capability fingerprints; suite runner ported to Cordon
  (blocker 3, second half).
- **v2.1 Accelerate**: native code generation — direct machine-code
  emission replacing the C++ backend (blocker 2) and shrinking the
  seed's role (blocker 1); native GPU backend feasibility (mission
  C-11) begins in parallel from v1.9, CPU remains the reference.
- **v2.2 Linkage**: knowledge topology, causal ablation, expert
  relations, cross-domain transfer measurement.
- **v2.3 Evolution**: the genome construct, expert split/merge,
  bounded architecture search, inheritance tests.
- **v2.4 Adaptive**: dynamic compute, grouped-query attention,
  multi-token prediction, native speculative decoding.
- **v3.0 Integrated**: native creation, training, evolution,
  compression, independent certification and rollback in one
  governed lifecycle.

The CORDON-ESSENCE-20T programme (docs/research/) runs across this
roadmap: its first milestone (shared core + specialist chunks +
native knowledge DB under a strict memory budget, vs the dense
control) is scheduled against v1.9/v2.0.
