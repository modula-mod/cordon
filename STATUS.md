# Cordon — Status

*Updated 2026-12-27, after the candidate integration of audit hardening,
native `.c1000`, and multimodal Foundation / Essence. This file
separates what is implemented, verified, proposed and imagined — the
charter's truth-over-claims rule, applied to ourselves.*

## Candidate integration (2026-12-27)

The tree combines the v1.9.0 audit fixes, the native `.c1000` stack,
and Cordon Foundation / Essence. Foundation loads BPE merges from a
`.cmodel` or an exported merges table and runs the 4.72M protocol
(`V=768, L=6, D=256, H=8, MLP=640, S_max=128`, tied RMSNorm/RoPE/SwiGLU)
in `.cor`, including `S=64` held-out windows, TSV relational eval, the
12 unseen reasoning probes, and Essence distill/certify on `CFND`.

## Native `.c1000` ultra-dense format (2026-12-27)

C1K1 is a first-party Cordon format, written 100% in Cordon
(`.cor`): range-coded low-rank tied factors, native `(x @ A) @ B`
inference, dense materialization as the equivalence oracle,
measured VmHWM, n-gram controls, and an unseen reasoning harness.
See `docs/C1000.md`.

## Implemented and verified — self-hosting (2026-12-26)

- **The Cordon compiler is written in Cordon** — `compiler/cordon.cor`
  (4,451 lines): lexer, parser, checker, C++ code generator, CLI
  (`check` / `build` / `run` / `train` / `distil` / `gate` /
  `lifecycle` / `infer` / `version`). It compiles `.cor` programs
  to native binaries.
- **Fixpoint proven** — stage2 and stage3 generated C++ are
  byte-identical (sha256 `d964bf3d…613e0`, 2026-12-26). Cordon compiles
  itself; the bootstrap seed is out of the trusted path.
- **Zero Python** — every `.py` file from the first implementation was
  deleted (Andrei's ruling: Cordon is not Python). The only non-Cordon
  code in the repo is the frozen bootstrap seed, `bootstrap/seed.cpp`.
- **Conformance suite** — `tests/run_tests.sh` (101 tests): bootstrap +
  fixpoint, positive checks (including the compiler checking its own
  source), exact native outputs, negative programs rejected with the
  right diagnostics, governance, isolation, distillation, packed
  training, and the v1.9.0 audit regressions.

## Implemented and verified — Phases A+B (2026-12-26)

- **Repository** — `modula-mod/cordon`, private, founded 2026-12-26.
- **Phase A foundations** — charter, roadmap with acceptance gates,
  language spec, 100-section spec map, ADRs, both founding
  specifications under `docs/spec/`.
- **Phase B semantics** — the language rules the Python prototype proved
  (scalar language, AI-declaration checking, honest Phase D refusal)
  were carried into the Cordon-written compiler and re-proven there.

## The One-Gigabyte Intelligence Runtime — CORDON-MISSION-03 (2026-12-26)

Packed inference is real: CPAK1 keeps int8/int4 weights packed
in residency (the old loader silently expanded them to f64), the
forward pass dequantises bounded tiles only, and every packed
artifact is re-evaluated on its own bytes after conversion.
Medium model: int8 deviation +0.0014 heldout at 36 tok/s (vs the
f64 oracle's 4.0), int4 +0.090. The virtual parameter engine
serves content-addressed chunks through a bounded page cache
(LRU, pinning, admission control, hash+size validation before
use): paged results are bit-identical to resident at 36–50%
residency, corruption is refused before execution, and a
synthetic 8-expert pool runs deterministically through a cache
holding 3 experts. The memory accountant enforces the 1 GB
contract's pools, checked against the kernel's VmHWM. Retrieval
reasoning learns governed facts with weights byte-identical and
answers UNKNOWN rather than fabricating. Full table, hashes and
limitations: docs/MISSION-03.md (pagebench 18 checks, reason 6).

## The Native Intelligence Constitution — CORDON-MISSION-02 (2026-12-26)

Six institutions as native Cordon modules under `core/`, with the
design rule enforced mechanically — no component grants itself
authority: GAIA proposes (its module contains no promotion,
approval or execution call; the suite greps for it), AKI judges
(VERIFIED / REJECTED / INSUFFICIENT_EVIDENCE / QUARANTINED /
UNKNOWN), the Governor decides (signed, expiring, revocable),
Nodus keeps knowledge by status, MAR executes exactly once
within budget and issues receipts, Ledger remembers in a
hash-chained, tamper-evident log. Two proof fixtures pass:
`tools/cycle.cor` (34 checks — the full GAIA -> AKI -> Governor
-> MAR -> Nodus -> Ledger cycle plus every rejection path) and
`tools/integrity.cor` (46 checks — the Intelligence Bus with role
enforcement, conflict coexistence and resolution, budget-aware
reasoning, fault recovery, the hash-bound Genome, the sandboxed
evolution laboratory with Pareto promotion, the interop
contract, adversarial tests). Architecture: docs/CONSTITUTION.md.

## Sparse architecture, acceptance gate, doctrine — v1.8.0 (2026-12-26)

Built to Andrei's order (sampled tokeniser, MoE, RoPE, learning
from validation, MoE-aware distillation) and to the Native
Evolution & Essence Architecture contract (ADR-004):

- **Sampled tokeniser**: BPE is learned from a corpus sample
  (default 5 MB, `--tok-sample`) instead of the full corpus; the
  full-corpus encode roundtrip is still verified exactly. On the
  59 MB library this removes the ~2-hour startup the first halving
  run paid (that run continues untouched as the dense baseline).
- **Mixture-of-Experts**: `experts:`/`topk:` model properties;
  per-layer router + equal-sized experts with gather/scatter tape
  ops (30/31) in both runtimes, Switch load-balancing auxiliary
  loss, and per-expert utilisation telemetry (stdout + `.usage`
  file). Tiny MoE proof: held-out 3.87 in 60 steps, every expert
  used, and the f64 governance path scores the same checkpoint
  consistently. Distillation reads the teacher's `.usage` and
  flags sub-2% experts as prune *candidates* — per spec s.08,
  utilisation alone retires nothing.
- **RoPE**: `rope: 1` replaces learned absolute positions with
  half-split rotary embeddings in both runtimes; checkpoints carry
  `experts/topk/rope` in their config (old checkpoints load as
  dense absolute-position models). The KV-cache stepper serves
  only the dense absolute-position architecture; MoE/RoPE models
  generate through the exact full-forward path.
- **Acceptance gate** (`cordon gate`): re-evaluates one exact
  checkpoint on the frozen corpus and binds the verdict to its
  SHA-256 in a `.gate` record; fail-closed on regression beyond
  epsilon, non-finite or mismatched scores. The halving loop now
  advances a generation only on a gate PASS — closing the hole
  where a retrained checkpoint inherited the distilled model's
  proof (found by external review, 2026-12-26).
- **Govern v3**: promotion binds bytes end-to-end. Proposals
  record the measured checkpoint's SHA-256 and are accepted only
  against the pinned evalproto-1 heldout corpus; promotion
  re-verifies the file's hash against the proposal, checks the
  provenance record names the same bytes, re-measures the exact
  artifact itself, and signs a v3 record carrying the evaluator
  identity. A byte-swap attack test is in the suite.
- **Development-only focus** (spec s.11): `--write-focus` mines
  the hardest training-corpus windows; `--focus` draws half of
  sampling from them. Frozen-evaluation items and item-level
  feedback never enter training.
- **Compliance gate** (ADR-004, mission C-02): `tools/compliance.cor`,
  Cordon-authored, inventories the tree and fails the release on
  any new foreign implementation; the four inventoried migration
  blockers (C++ seed, C++ codegen backend, shell orchestration,
  demo front-end) are printed on every run.
- **CORDON-ESSENCE-20T** research programme opened
  (`docs/research/`): three tracks (generative parameter
  compression, virtual intelligence architecture, intelligence
  outside weights), three metric families, compression-curve
  method. No capability claims.

## Speed + essence: the f32 LM and distillation — v1.7.0 (2026-12-26)

Andrei's direction: train quicker and more efficiently, become
smarter, and learn to keep the essence — train big, then concentrate
the knowledge into half the parameters, with GAIA/AKI validating and
the system learning from the validation. Implemented:

- **The language model runs on the f32 runtime** (`runtime/lm32.cor`):
  a faithful port of the f64 transformer (same parameter names and
  order) onto tensor32, which gained the three ops it lacked
  (row-max, column slice, column concat, with hand-written adjoints).
  Checkpoints save through the standard format (f32 converts to f64
  losslessly), so governance, inference and lifecycle evaluation are
  unchanged; provenance records `precision f32`. Measured, same
  workloads, end-to-end including tokenisation: tiny model 60 steps
  9,549 ms (f64) → 715 ms (f32); medium model 10 steps 273 s → 154 s
  (~1.8x). The lifecycle construct trains in f32 by default
  (`precision: "f64"` opts out). The port flushed out a real latent
  bug: `t32sum_axis1` returned a rank-1 shape instead of [rows, 1],
  silently corrupting every downstream broadcast — fixed, with the
  port's tests as the regression net.
- **Distillation** (`cordon distil`): a smaller student (chosen width
  / layers) learns from a teacher checkpoint's temperature-softened
  probabilities plus the real data (alpha-blended hard/soft
  cross-entropy). Provenance records the teacher as parent and the
  distillation parameters. With `--eval`, the run ends in an
  **essence proof**: student and teacher are both scored under
  evalproto-1 on the frozen corpus, and the student must land within
  epsilon of the teacher or the distillation is declared failed.
  First proof, tiny scale: a width-16 student at 37% of its teacher's
  parameters scored 5.430 vs the teacher's 5.477 on the frozen eval —
  PASS, and slightly better than the teacher on unseen text (the
  known regularisation effect of soft targets). The medium-scale
  proof is the meaningful one and is queued behind the 3,000-step
  teacher.
- Suite 44/44.

## The lifecycle construct — v1.6.0 (2026-12-26)

Andrei's direction, on the external review's closing point: build
towards continuous improvement as a first-class language construct —
and Cordon is the foundation the Moliboos will stand on, so this is
the godchild's spine, not a side feature. Implemented:

- **`lifecycle` declaration + `cordon lifecycle <file>`**: one
  governed cycle from a declaration (data, eval, channel, serve /
  registry, steps). The toolchain verifies the eval corpus IS the
  frozen protocol corpus (hash-pinned), trains, evaluates, and
  applies the channel policy. Demo channel: publish only on
  frozen-eval improvement, atomically, hash-verified. Production
  channel: only ever proposes into the governed registry —
  promotion remains a keyed human action outside the process, by
  construction. Demonstrated live: cycle 2 of the demo lifecycle
  scored WORSE (4.84 vs 4.65) and the gate correctly refused to
  publish. `examples/lifecycle_medium.cor` is the real model's
  declaration.
- **Dataset isolation, toolchain-enforced**: `cordon train` refuses
  any training data whose SHA-256 matches a frozen eval corpus.
  No flag overrides it.
- **Provenance**: every `cordon train` writes `<ckpt>.prov` —
  checkpoint hash, data hash, parent checkpoint hash, parent's
  provenance hash (a hash chain through training history), steps,
  model config, protocol. `govern promote` now REFUSES checkpoints
  without provenance and binds the provenance hash into the signed
  record.
- `tools/learn_forever.cor` remains as the shell-loop generation of
  the same idea; the lifecycle construct supersedes it.
- Suite 42/42.

## Signed governance + frozen evaluation — v1.5.0 (2026-12-26)

An external review (ChatGPT, via Andrei) of v1.3.0 found: bare-name
approval is not authorisation; the learner evaluated on its own
growing pool; learner subprocess results went unchecked. Follow-up
review added: HMAC ≠ proof of humanity; freeze the protocol, not
just the data; transactional promotion; five acceptance criteria.
All accepted and implemented:

- **Signed governance (govern v2)**: new `sha256` language builtin
  (verified against the standard test vectors). Promotion/rollback
  require `--key <keyfile>`; records are HMAC-SHA256-signed over a
  canonical serialisation binding checkpoint SHA-256, eval dataset
  SHA-256, metric, protocol id, approver and decision; records are
  hash-chained; the registry binds itself to the first approver
  key's fingerprint. `govern verify` detects any modification;
  `govern anchor` prints the chain head for external recording.
  Stated honestly in the tool: an HMAC proves key possession, not
  humanity; Ed25519 is the recorded future step. Suite proves:
  no-key blocked, wrong-key blocked, regression blocked, tamper
  detected, rollback signed.
- **Frozen evaluation protocol** (`docs/eval-protocol.md`,
  `evalproto-1`): immutable eval corpus (*The Time Machine*, hash
  pinned, never trained on) + a separate restricted audit corpus
  (*A Christmas Carol*) for periodic audits only. The learner now
  evaluates ONLY against the frozen set, so cycle scores are
  comparable. Governance records carry protocol + data hash.
- **Transactional learner**: the cycle is an explicit state machine
  (FEED → TRAIN → INTEGRITY → EVALUATE → PUBLISH → VERIFY) with
  exit codes checked at every stage; publication is atomic
  (temp + move) and verified by re-hashing the live file; any
  failure preserves the previous served model. Channel separation
  is explicit in code: the learner publishes only to the demo
  channel and holds no approver key; production promotion exists
  only as `govern promote` with a keyed human approval.
- **Roadmap note** (from the same review): continuous improvement
  as a first-class language construct — dataset isolation,
  provenance and publication authority enforced by the compiler —
  is recorded in ROADMAP as the distinctive long-term direction.
- Suite 38/38.

## f32 runtime + library — v1.4.0 (2026-12-26)

- **f32 is real now**: codegen lowered `f32` to C++ `double` — a
  silent fiction the new f32 work exposed. `cpp_type` (seed +
  compiler) now maps f32 → `float`. Fixpoint intact.
- **`runtime/tensor32.cor`**: a full f32 autograd tape (broadcast
  binops, unary ops, matmul with a parallel f32 backend builtin,
  transpose/reshape/sum/mean/sum_axis1, AdamW, RNG) — half the
  memory traffic of the f64 runtime. Proofs
  (`tests/tensor32_proofs.cor`): gradcheck worst error 1.3e-06,
  XOR learned (loss 0.0003), and a benchmark on an LM-shaped
  workload: **f32 ≈ 9–12.6 ms/step vs f64 ≈ 21.6–24.1 ms/step —
  about 2× faster**. Step 1 of the f32 migration; the LM port onto
  tensor32 is the follow-on, not yet done. Checkpoints stay
  f64/int8/int4 (f32 is a compute mode).
- **Dataset library**: eight more public-domain books prepared by
  the toolchain's own dataset tool (Frankenstein, Dracula,
  Moby-Dick, Jane Eyre, Great Expectations, A Tale of Two Cities,
  Dorian Gray, Jekyll & Hyde) — combined library corpus
  **10,957,438 bytes / 12 books**, card in
  `docs/datasets/english-library.md`.
- **Chat demo**: the page now sends the recent conversation and the
  server prompts with its tail (~140 chars), so replies continue a
  thread instead of echoing a single line; the footer states this
  honestly. Deployed and verified live.
- Suite 34/34.

## Speed, compression & autonomy — v1.3.0 (2026-12-26)

Andrei's direction: Cordon is both a coding language and an LLM
language — very fast, reliable, efficient, autonomous (learning never
stops, feeds itself), compression everywhere.

- **Speed pack**: parallel elementwise backend (`par_elem1/2`,
  bit-identical, wired into binop/unop/acc_grad above 65,536
  elements); `-O3 -march=native` codegen; configurable training
  `batch` (medium model now 16). One catch, caught by the suite:
  `-march=native` enabled FMA contraction, which rounds differently
  and broke bit-identical parallel-vs-scalar matmul — codegen now
  adds `-ffp-contract=off`, because Cordon's charter values
  bit-exact reproducibility over the FMA gain (parallel matmul
  still measures ~12× vs scalar in the proofs). Measured on the medium config,
  fresh 10-step probes on the same VM: tokens/second improved
  ~1.6–2× and held-out at step 10 improved (5.87 vs 6.08) from the
  larger batch. Honest note: the tape still costs per-element
  overhead — f32 compute and deeper op fusion are the next speed
  frontier, named here, not claimed.
- **int4 checkpoints** (`--compress int4`): half a byte per value,
  nibble-packed with per-tensor scales. Tiny model: 25,536 bytes
  (109× vs text, ~half of int8), held-out drift +0.052 (int8: +0.0016)
  — the size/quality ladder is now text 2.79 MB → f64 binary 1.12 MB
  → int8 48.8 KB → int4 25.5 KB, every rung measured.
- **Autonomy** (`tools/learn_forever.cor`, written in Cordon): an
  endless learner. Each cycle it feeds itself the next public-domain
  book from a built-in Gutenberg manifest (verified, prepared by the
  dataset tool, appended to its pool), trains 150 more steps resuming
  from its latest checkpoint, has the result independently evaluated,
  and publishes an int8 model to the chat demo **only if held-out
  improved** — the Phase F regression gate survives autonomy.
  Runs as a capped systemd service (2 GB / 250% CPU) so it can never
  starve production. New builtin: `file_exists`.
- Suite 33/33.

## Datasets + tokenizer fix — v1.2.1 (2026-12-26)

- **Datasets, remade into Cordon**: four public-domain books fetched
  (Shakespeare; Alice; Sherlock Holmes; Pride and Prejudice) and
  prepared by `tools/dataset.cor` itself into `datasets/prepared/`
  (combined 2,553,185 bytes), with a dataset card
  (`docs/datasets/english-books.md`) recording sources, licences,
  sizes and sha256 hashes.
- **Bug fixed — silent BPE cap**: Phase D code capped merges at 64
  regardless of the declared vocab (a vocab-768 model silently got
  320). Removed; the only limit left is a loud error above 2,048
  merges. Silent caps are exactly what the charter forbids.
- **BPE training rewritten**: pair counting was O(tokens × distinct
  pairs); now a direct-indexed count table, O(tokens) per round.
  Probe on the combined corpus: vocab 768 (512 merges), 1,084,104
  tokens, roundtrip OK; held-out 7.05 → 6.08 in the first 10 steps.
- `examples/lm_medium.cor`: ~1.0M params (768 vocab, 4 layers,
  width 128, seq 64). Full training runs chunked via the proven
  bit-identical resume (100-step chunks, checkpoint per chunk).

## Inference & backend pass — v1.2 (2026-12-26)

- **`cordon infer`** — loads any `.cmodel` (text v1, binary f64,
  binary int8; int8 weights dequantise at load) and generates.
  Greedy output from the int8 checkpoint is **token-identical** to the
  f64 model on the suite's 40-token test.
- **KV-cache generation** — one token per step with per-layer K/V
  caches; greedy output **bit-identical** to the uncached generator
  (suite-proven), **2.05 vs 8.45 ms/token (4.1×)** within the context
  window. Honest limit: past the window, absolute positional
  embeddings force a cache rebuild per slide (measured 5.7 vs 7.7
  ms/token) — relative positions (RoPE) are the real fix and are
  future work, recorded here rather than hidden.
- **Parallel CPU backend** — `par_matmul` builtin: row-partitioned
  multithreaded matmul in the generated code, used by the tensor
  runtime above 262,144 multiply-adds. Results **bit-identical** to
  the scalar path (same accumulation order); measured 8 ms vs 86 ms
  on a 300×300 matmul (~10×). This is the Phase E "one accelerator
  backend" in CPU form; no GPU exists in the build environment, and
  none is claimed.
- Suite **32/32**. Showcase charts from real runs live in the chat
  report of 2026-12-26 and the numbers above come from those runs.

## Compression & efficiency pass — v1.1 (2026-12-26)

Measured on the 46,528-parameter model (same seed, same 120 steps):

- **Binary .cmodel v2** — raw-byte payloads: 2,782,635 → **1,119,065
  bytes** (2.5×), bit-identical held-out loss on load (lossless).
- **Int8 checkpoint storage** (`--compress int8`) — **48,831 bytes**
  (57× smaller than text, 23× than binary f64); held-out drift
  +0.0016 (3.9378 → 3.9393). Carries no optimizer state: for storage
  and inference, resume from it is approximate — documented, not hidden.
- **Tied embeddings** (`tied: 1` in the model declaration) — the output
  head reuses the embedding matrix: 35,968 params instead of 46,528
  (−22.7%) and no wout/bout tensors; held-out 4.11 vs 3.94 at 120 steps
  on the tiny corpus (fewer parameters, slightly less capacity — the
  trade-off is reported, not spun).
- **-O2 codegen** for build/run (was -O1).
- Language grew `f64_byte` / `bytes_f64` / `f64_bits` / `bits_f64`
  builtins to make binary formats possible. Suite **29/29**.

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

## Audit hardening — v1.8.1 (2026-12-26)

An external audit of this repository was verified claim by claim;
the true findings are fixed here. Authority: Nodus verifies the
Governor MAC before canonicalising, the Governor denies unknown
proposal kinds by default, revocations count only with a valid
MAC, and MAR refuses sandbox-escaping file names (six adversarial
checks added; integrity fixture now 46). Evaluation: distil exits
non-zero on a failed essence proof and the suite asserts PASS;
the gate is pinned to evalproto-1 by default (research scoring is
explicitly labelled) and scores 32 windows by default. Isolation
is canonicalised (trailing-whitespace and CRLF/containment
variants of a frozen corpus are refused). The suite no longer
uses Python (tools/fcheck.cor). Committed build artefacts
(halving/) and the failed WikiText downloads were removed from
the tree; CI runs the bootstrap fixpoint and the suite on push.
Remaining audit items, verified with repros and queued: checker
ergonomics (var parameters, named arguments, reassignment and
argument type checks, break outside loops).

## Audit hardening — v1.9.1 (2026-12-27)

The v1.9.0 (`24a8cbc`) audit findings are closed in source:

- **Nodus authority**: `nod_promote` and `nod_resolve` verify the
  Governor decision (MAC, expiry, revocation) and bind it to the
  claim or challenger being acted on. Forged, expired, revoked and
  cross-proposal decisions are refused.
- **TOKP genqual isolation**: decoded packed corpora run through the
  same genqual prompt scan as plain text.
- **genqual-2**: `--battery 2` scores only the sealed 16-item set
  and prints the matching `/16` denominator.
- **CWD-independent eval isolation**: frozen eval corpora are located
  via `CORDON_ROOT`, cwd parents, and the compiler binary's directory,
  so containment holds when `train` is invoked from `/tmp`.
- **`distil --eval`**: pinned to evalproto-1 by default; `--research`
  is required for unpinned data and is labelled `research`, never
  `evalproto-1`.
- **Scripts**: `run-arms.sh` resolves the repo root from its own
  path and separates protocol scoring from research probes;
  `ratchet-loop.sh` refuses to mint a promotion key unless
  `--experiment-ephemeral-key` is explicit.
- **Checker / runtime**: mutating a `let` array is a check error;
  `write_file` reports stream failure; `cordon build` honours `CXX`;
  `to_i64` / `to_f64` still return 0 on parse error because
  checkpoint loaders and field parsers rely on that contract;
  open-addressed tables in battery, probe and genquality refuse to
  spin when full; `route_expert` guards `n_experts <= 0`; atoms
  stores full definition text.
- Suite 101/101. Fixpoint: stage2 C++ == stage3 C++
  (sha256 `07a9f762ab8dc1ac5d3d7aa109c231df3c4563e8f516d6f16d2ef4798b72a947`).

## Governance closure — v1.8.2 (2026-12-26)

Second external review, verified in source and closed: rollback
state (promoted_state) read a rollback target's score from the
UNSIGNED entry line, so an unsigned edit could move the regression
baseline. Promoted state now derives only from signed PROMOTE
records; promotion blocks when a baseline score cannot be
established from signed records. `govern verify` additionally
checks each promoted artifact's bytes against its signed
ckpt_sha (absent artifacts are reported as skipped, never silently
passed), and rollback refuses unless the target's bytes still
match its signed promotion record. Three suite tests cover the
forged-baseline, swapped-artifact-verify and swapped-rollback
cases (suite 61 tests). Record format unchanged — existing
registries remain valid.

## Verification before trust — v1.8.3 (2026-12-26)

Third review point, verified in source and closed: promote and
rollback checked the key fingerprint, then consumed the signed
records without validating the MAC chain in the same invocation
(the standalone verify command did). Both mutations now run the
full chain validation (verify_chain: fingerprint, prev linkage,
every signature, unknown record kinds rejected) as a mandatory
precondition and refuse on any defect. Activation also refuses
when the selected artifact is missing (promote's candidate check;
rollback's target check, v1.8.2). One suite test covers
promote+rollback on a tampered registry (suite 62 tests). With
this, the governance hold conditions from the external audits are
all closed in source.

## Checker ergonomics + top-k — v1.8.4 (2026-12-26)

The audit's compiler findings, each verified with a repro, are
fixed in the checker: var parameters are mutable as declared;
named arguments count, bind by name and are type-checked (codegen
emits them in parameter order); assignment and call-argument type
mismatches fail in `cordon check` instead of leaking to g++;
break/continue outside a loop are check errors. One addition from
testing: var parameters require lvalue arguments (a mutable
reference cannot bind a literal), rejected with an explicit
message. Inference gains --topk sampling: the distribution is
restricted to the k highest-logit tokens and renormalised; with
top-k off, generation is bit-identical to before (verified), and
--topk 1 equals greedy. Two suite tests lock both in (suite 64).
