# ADR-003 — Cordon is written in Cordon (self-hosting), via a minimal bootstrap seed

**Status:** accepted, 2026-12-26 · **Decider:** Andrei (founder)
**Supersedes:** ADR-001 (Python reference host — rejected by Andrei:
"Cordon is not Python, or Java, HTML, etc."; then, offered C++/Rust/C,
Andrei chose: "We should rewrite it in Cordon.")

## Decision

The Cordon compiler is written **in Cordon** (`compiler/cordon.cor`),
compiled to a native binary. The Python implementation is deleted in
full — compiler, runtime, tools and tests. Nothing of it remains.

## The bootstrap problem, answered honestly

A language cannot compile itself before anything can compile it. Every
self-hosted language (Rust, Go, Zig) starts from a **bootstrap seed**:
the smallest possible foreign-language program that can compile the
first version of the compiler, after which the language compiles itself.

Cordon's seed is `bootstrap/seed.cpp`: a single-file, dependency-free
C++17/20 transpiler for a documented subset, **Cordon-S**
(`docs/BOOTSTRAP.md`). It is:

- **not** the Cordon compiler — it has no checker, no AI declarations,
  no tensor support, and clear errors for anything outside Cordon-S;
- **frozen** — it changes only if Cordon-S changes, by an ADR;
- **a match, not the fire** — once lit, the real compiler is Cordon.

## The self-hosting proof (fixpoint)

1. seed compiles `compiler/cordon.cor` → stage1 compiler.
2. stage1 compiles `compiler/cordon.cor` → generated C++ #2 → stage2.
3. stage2 compiles `compiler/cordon.cor` → generated C++ #3.
4. **#2 must equal #3 byte-for-byte.** Then the compiler demonstrably
   compiles itself, and the seed is no longer in the trusted path for
   day-to-day work (it remains only for from-nothing rebuilds).

## What the Cordon compiler does (v0.3)

- `cordon check <file.cor>` — full front end: lexer, parser, checker
  (the Phase B rules), including model/train/evaluate/improve validation.
- `cordon build <file.cor> -o <out>` — transpiles Cordon-S + the scalar
  language to C++ and builds a native binary with the system C++ compiler.
- `cordon run <file.cor>` — build + execute.
- AI declarations are checked, never executed (Phase D rule, unchanged).

## Consequences

- Phase C's Python tensor runtime is deleted with the rest. The tensor
  runtime returns as `runtime/tensor.cor`, written in Cordon on the
  self-hosted compiler (arena-based autograd graph), as the next slice.
  Until then Phase C is *specified and formerly proven*, not present —
  STATUS.md says exactly that.
