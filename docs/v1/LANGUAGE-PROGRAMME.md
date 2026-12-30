# The Language Programme — purity migration and the road to a better Cordon

*Cordon Language programme, Phase 2. Companion to
`docs/v1/PURITY-AUDIT.md`. Andrei's charge (2026-12-29 23:49):
"Ensure it's 100% pure Cordon! Make the actual Language much
better — more fast, more enhancing, more perfect. We need to
make Cordon the language of the century."*

## Governing rules for every step

1. **The fixpoint is the proof, and the proof is never broken.**
   Every migration step lands only with stage2==stage3 verified
   after it. A step that breaks the fixpoint is reverted, not
   argued with.
2. **The compliance gate is the scoreboard.** Each step re-runs
   `tools/compliance.cor`; the violation/blocker counts must move
   the right way or the step is not done. Baseline at programme
   start (measured, 2026-12-29): **FAIL — 39 violations,
   23 blockers.**
3. **No step merges to main** without the mandatory compiler +
   compliance checks green or explicitly Andrei-waived
   (2026-12-29 23:45 rule). This programme works on its isolated
   branch (`cordon-language/purity-programme`) until then.
4. **A missing primitive becomes a Cordon feature** (ADR-004).
   Migrations are not transliterations: where Python was used
   because Cordon lacked JSON, hashing, signing or HTTP
   ergonomics, the language/runtime gains the primitive first,
   in Cordon, and the tool follows. This is where the purity
   programme and the language-improvement programme are the
   same programme.

## Part 1 — The migration sequence (ordered by doctrinal weight)

**M0 — Stop the bleeding (immediate, procedural).** No new
foreign-language files in the repo, in any track, from this
point: new tooling is written in Cordon or it is not written.
Remove the two committed `.pyc` artefacts and extend the gate to
scan `.pyc` and the live serving trees (audit findings, gate
gaps). Cost: near zero. Effect: the count can only fall.

**M1 — Seal → Cordon.** The governance engine and issuance tool
are the worst live blocker: a shell+Python chain guards the
serving path, and `seal_guard.sh` isn't even in the repo.
Requires first: Ed25519 + SHA-256 as runtime primitives (in
Cordon — see Part 2, B2), and a canonical-JSON emitter. The
engine becomes a Cordon binary in the serving path; the guard
shell script disappears into it. Evidence bar: the full signed
tamper suite re-run against the Cordon engine, verdicts
identical, plus the serving-path health proof the Seal track
already established. *This step also unblocks Seal's own
roadmap: signing authority stays separate from the serving
process, now by construction inside one audited binary.*

**M2 — Certification + measurement → Cordon.** `certscore.py`,
`cert_diff.py`, `measure_pack.py`. The programme's public
numbers must be produced by the language they describe.
Requires: JSON parsing in Cordon (B2). Evidence bar: the sealed
forms re-scored by the Cordon scorer reproduce the Python
scorer's published rows exactly; the planted-collision
self-test still caught.

**M3 — Bleed → Cordon.** The verdict machinery (PROVEN /
TESTING / CONTRADICTED / UNKNOWN, reproduction bundles) becomes
a Cordon tool speaking to Pandora's native API. Evidence bar:
the 62/62 unfamiliar set and 33/33 foundation set re-run with
false-PROVEN still 0 — the marks must survive the migration
unchanged, because other work now trusts them.

**M4 — Training orchestration → Cordon.** `ace_loop.py`,
`ace_diff.py`, `atomic_drive.py`. The pattern already exists:
`ace_model.cor` runs probe/burst in Cordon; the steering joins
it. Evidence bar: one full ACE iteration (profile → mix → diff
→ burst → lineage decision) driven end-to-end by Cordon, with
the lineage rules (advance only on demonstrated improvement +
approval; quarantine on regression) enforced identically.

**M5 — Serving boundary → Cordon-served.** `cordon_proxy.py`,
`pandora_relay.py`, `pandora_public_proxy.py`,
`chat_server.py` (ADR-004 blocker 4, open since 2026-12-26).
The language already has the primitives — `net_listen`,
`net_listen_local`, `net_connect` are implemented and
documented (docs/LANGUAGE.md) — so this is application work,
not research. The demo and the proxies become Cordon services;
Python leaves the serving path entirely.

**M6 — Shell orchestration → the Cordon runner** (blocker 3).
`tests/run_tests.sh`, the loop/watcher scripts, the Seal proof
harnesses, `preview-refresh.sh`, and the verification-flavoured
host scripts (`verify_checkpoints.sh`,
`verify_rc2_integrated.sh`) move into Cordon-authored runners.
What remains in shell is only what C-005 permits: build
invocation and process start — the `deploy/vps` provisioning
and service glue, named as harness, carrying no logic.

**M7 — Class (b) instruments, in measured order.** Generators
that feed gates first (`certgen.py` — a sealed instrument's
generator should not be foreign — then the ACE/atomic
generators and the Phrasing Forge), corpus tooling next
(C-004 names it: `acquire*`, `gensynth`, `overlap`), then the
research instruments (Oasis state/claims, Pandora Compress
tooling incl. retiring the Python `paged_server.py` experiment
into the native Pandora path or out of the tree).

**M8 — The deep blockers (1 & 2), landed last, started now.**
`bootstrap/seed.cpp` shrinks to audit-only and the C++
code-generation backend is replaced by direct native emission
(machine code / object files — the only outputs C-007 permits
without exception). This is the v2.1 Accelerate work ADR-004
already targets; it is the hardest engineering in the programme
and the step that makes "100% pure" a sentence that can be said
without an asterisk. Feasibility and design start in parallel
with M1–M7 (CPU target first, per ADR-004); the cutover lands
when the native backend reproduces the fixpoint — the compiler
compiling itself to identical stages through the new backend is
the acceptance test, and nothing weaker is.

**End state, defined in advance:** compliance gate PASS with
zero violations and zero blockers beyond the C-005-permitted
bootstrap-class harness; every doctrine-named function —
language, training, evaluation, inference, optimisation,
governance, dataset tooling — implemented in Cordon; the seed
audit-only; the backend emitting machine code. Anything less is
reported as a percentage, never as purity.

## Part 2 — Making the language better

The audit and the programme's own builders, not taste, supply
this agenda. Items are ordered by how many migrations and how
much daily pain they unblock.

### Faster

- **Compile time.** Measured baseline (2026-12-29, this box,
  niced): building a 3-file tool (`runtime/tensor.cor`,
  `runtime/lm.cor`, `tools/compliance.cor`) takes **12.6 s
  wall**, the bulk of it in the generated-C++ step
  (`g++ -O3`, `compiler/cordon.cor`:2867) — every Cordon build
  pays a foreign compiler's full optimisation pass. Work, in
  order: (i) publish compile-time as a tracked metric (the
  toolchain builds itself; time it every release); (ii) a dev
  optimisation tier (fast, lightly-optimised codegen for the
  edit-compile-test loop; full optimisation for releases);
  (iii) incremental compilation once modules exist (B1) —
  today any change recompiles the world; (iv) the native
  backend (M8) removes the middleman entirely.
- **Runtime / training throughput.** Measured anchors: ACE
  bursts ≈530 tok/s on the shared box; the Phase 3 precedent
  (439.5 → 766 tok/s, bit-identical, by kernel parallelisation)
  proves the runtime responds to this work; the Surge track is
  on it now. Compiler-side: the generated code's OpenMP and
  `-march=native` flags are already set; the remaining wins are
  kernel-level and, long-term, native-backend codegen quality.

### Better (expressiveness & ergonomics)

- **B1 — Modules and imports.** The single largest gap, named
  in the language's own spec (docs/LANGUAGE.md, "Not yet in
  v0.1": *modules and imports* unimplemented). Its absence is
  visible everywhere: tools are monoliths (the compiler is one
  ~4,000-line file; `ace_model.cor` likewise), shared helpers
  are re-declared per file because there is no other way, and
  every programme is built by listing runtime sources on a
  command line. Modules unblock incremental builds (Faster),
  a standard library (B2), and tools that compose instead of
  concatenate.
- **B2 — A standard library where the migrations need it.**
  JSON parse/emit (Seal, Bleed, certification, measurement all
  speak JSON — today they speak it in Python), SHA-256 and
  Ed25519 in the runtime (Seal's signing must not depend on a
  foreign crypto library), string/path/file libraries (the
  gate's own source hand-rolls `ends_with`, `has_sub`,
  `substring` loops), and an HTTP client/server polish on the
  existing `net_*` primitives (M5). Each library lands as
  Cordon, with tests, *before* the migration that consumes it.
- **B3 — Governed process primitives.** 103 `system(` call
  sites in `.cor` sources shell out for file moves, finds and
  compiler invocations. Typed, governed runtime primitives
  (file ops, directory listing, process spawn with captured
  output) shrink the trusted surface and the audit's soft spot
  together.
- **B4 — The spec's own list, in its order:** pattern matching;
  traits/generics/effects checking; ownership/borrow
  enforcement; `@memory(...)` budget contracts; then the
  developer surface — formatter, REPL, LSP
  (docs/LANGUAGE.md). Each arrives with its phase and its
  tests, per the spec's own rule — or it does not arrive.

### More perfect (the correctness surface)

What the compiler proves **today**: the self-hosting fixpoint
(stage2==stage3, byte-level), model-field constraints at
compile time, the compliance gate, sealed evaluation
instruments, and — at artefact level — Bleed's marks and Seal's
signatures. That is already an unusual amount of proof for a
young language. What it could prove, in the house's own
philosophy (a claim carries its mark; unproven is labelled,
never silent):

- **P1 — Translation validation for codegen.** The fixpoint
  proves the compiler is *self-consistent*; it does not prove
  any single compilation *correct*. Per-build evidence that
  generated code preserves source semantics — sampled or
  structural at first, growing with the native backend (M8),
  whose simpler output makes validation tractable.
- **P2 — Provenance emitted by the compiler itself.** Every
  artefact the toolchain produces should carry its status the
  way Seal carries a model's: built-from hashes, toolchain
  stage, verification state — PROVEN/TESTING marks for code,
  not just for claims. Bleed's discipline, applied to the
  build.
- **P3 — A smaller trusted base.** The seed (audit-only after
  M8), the subprocess surface (B3), and the bootstrap-class
  shell that remains: each is a place the system trusts without
  proof. The programme's direction is monotonic — the trusted
  base only ever shrinks, and the audit re-measures it every
  phase.
- **P4 — Effects and ownership, when they land (B4),** are the
  long-term surface: a compiler that can prove a training
  programme cannot touch a frozen evaluation set, or a serving
  programme cannot read a signing key, turns tonight's
  governance rules from procedures into theorems. That is the
  honest end of the road this programme starts on — stated as
  direction, not as schedule.

## Sequencing against the rest of the programme

The atomic programme's bursts own the box's heavy compute;
language work queues behind them at low priority (this audit
was produced under `nice` throughout, and its one compile —
12.6 s — is the scale of step this programme mostly needs).
M0 is procedural and immediate. M1–M7 are tool-scale builds,
each independently landable on this branch with its evidence
bar. M8 is the long pole and runs as a parallel feasibility
track under the Phase 6 pattern (isolated branch, fixpoint
preserved). Nothing in this programme touches the live
preview, Pandora's serving path, or any track's run
directories; serving-path changes (M1, M5) land only through
the owning tracks' own health proofs.

*Baseline for all future claims: compliance FAIL, 39
violations, 23 blockers (measured 2026-12-29 at `aae6e4a`).
Every phase report leads with the new counts.*

## Progress log

**2026-12-30 — remediation opened (Andrei: NO WAIVER, 00:22).**
The next fast-forward of main happens only when the full
suite says COMPLIANCE: PASS; this log is the running record.

- **M0 — DONE.** The two committed `.pyc` artefacts are
  removed from the tree. The compliance gate is extended to
  flag `.pyc`/`.pyo` as `COMPILED PYTHON ARTIFACT (C-001)`
  violations (gate gap found by the audit); evidence: the
  extended gate rebuilt and run — tree verdict unchanged
  (FAIL, 39 violations: the `.py` files are the remaining
  work, not hidden by the extension), and a scratch tree
  containing one dummy `.pyc` now fails with the new
  violation line. Remaining M0 item, procedural and in
  force from 2026-12-30: no new foreign-language files in
  any track.
- **M1 — UNDERWAY, crypto first.** Seal's port needs
  Ed25519 + SHA-512 inside the language (Phase 2 item B2).
  Step 1 landed: `runtime/sha512.cor` — SHA-512 in pure
  Cordon (32-bit-half arithmetic, exact in i64; constants
  generated by exact integer sqrt/cbrt of primes), proven
  by `tests/sha512_proofs.cor` against the FIPS 180-4
  vectors (empty, "abc", 112-byte two-block): **all
  vectors pass**. Next: Ed25519 (field arithmetic on
  26-bit limbs, verify first — the engine's need — then
  sign for the tool), then the Seal engine/tool ports
  with the signed tamper suite re-run for identical
  verdicts.
- Counts after this step: **39 violations, 23 blockers**
  (unchanged — crypto is foundation, not yet a port).
  Fixpoint: untouched (no compiler sources modified; the
  gate edit is to a tool, and the suite's bootstrap proof
  remains the standing verification).
