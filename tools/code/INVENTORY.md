# tools/code — language inventory declaration

Declared 2026-12-30, in the open, per the purity programme's rule
that nothing extends the C-001 inventory silently
(`docs/v1/PURITY-AUDIT.md`).

**This directory adds zero Python files.** Its contents:

| File | Language | Fate |
|---|---|---|
| `extract.cor` | Cordon | native — no action |
| `tests/wgclock_c1.cor`, `wgclock_c2.cor`, `wgclock_c3.cor` | Cordon | native — no action |
| `mutants/wgclock/*.cor` (added per run) | Cordon | native — no action |
| `reader.sh`, `propose.sh`, `verify.sh`, `pack.sh` | POSIX shell | the estate's existing harness language (`tests/run_tests.sh` precedent; ADR-004's shell class). A Cordon port is owed if this pipeline becomes a serving component; as programme tooling it stands in the shell class, declared here. |
| `specs/*.md`, `packs/**` | documents / run artefacts | n/a |

Runtime dependencies are the self-hosted Cordon compiler and the
system `date` binary (used as an *independent oracle* for civil-date
expectations — invoked, not vendored). No file in this directory is
Python; nothing here needs a port to satisfy C-001, and the shell
files are declared rather than silent. Formal inventory *decisions*
remain governance's; this declaration is the opposite of a silent
extension — it is the record governance rules on.
