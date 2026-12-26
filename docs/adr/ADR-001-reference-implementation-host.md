# ADR-001 — Reference compiler host language: Python (stdlib only), for Phase B

**Status:** SUPERSEDED by ADR-003, 2026-12-26. Andrei rejected this
decision ("Cordon is not Python, or Java, HTML, etc.") and chose a
self-hosted rewrite: the compiler is now written in Cordon. All Python
files were deleted from the repository the same day. This ADR is kept
only as the record of the rejected path.

**Was:** accepted, 2026-12-26 · **Deciders:** Andrei (founder), Matei (implementer)

## Context

Phase B needs a lexer, parser, checker and reference executor fast enough to
pin the language semantics down with tests. The build machine offers Python
3.12 and Node 24; no Rust/Go toolchain is installed. The Master Spec (§03)
explicitly permits Python as an *external test oracle during compiler
development*, without it becoming a production dependency of Cordon models.

## Decision

The Phase B reference compiler is written in **Python 3, standard library
only** — zero third-party dependencies. It is a *reference implementation*:
its job is semantics + tests, not performance.

## Boundaries this decision does NOT cross

- No Cordon model will ever depend on Python at production time.
- No third-party ML framework is used anywhere (no torch, no numpy).
- The language semantics defined by this implementation (grammar, checker
  rules, diagnostics) are the contract a future native compiler (Rust or
  self-hosted Cordon, decided by a later ADR) must reproduce, verified by
  the same test corpus.

## Trade-offs

- Pro: fastest path to a tested, honest Phase B; readable reference code;
  the test corpus becomes the conformance suite for any rewrite.
- Con: interpreter speed is irrelevant-by-design but must never be quoted
  as Cordon performance. Any benchmark from this host measures Python.
