# Dataset card — real-library

**File:** `datasets/prepared/real-library.txt`
**Size:** 59,125,144 bytes (~59 MB)
**SHA-256:** `cb1c0c407e9a5c5a1c0f5d5331fcecf5247f9b95741163eb34aee2c94fff0bcc`
**Prepared:** 2026-12-26, with `tools/dataset.cor` (the Cordon dataset
tool: Gutenberg header/footer removal, CRLF→LF, printable-ASCII
filtering, newline collapsing; case and punctuation preserved).

## Contents

60 public-domain books from Project Gutenberg: the 12 of
`english-library` plus 48 more classics across fiction, philosophy,
history and science writing — Machiavelli, Hume-era political theory
(Locke, Smith), Plato, Kant, Nietzsche, Marcus Aurelius, Darwin-era
natural history in narrative form, Dickens, Dostoevsky, Tolstoy,
Joyce, Conrad, Melville-era adventure, the King James Bible, Sun Tzu,
and more. Full per-book files are kept under `datasets/raw/pg*.txt`
and `datasets/prepared/books/`.

Source: Project Gutenberg (public domain). Retrieved from
gutenberg.org, 2026-12-26.

## Relationship to the frozen evaluation protocol

This corpus is **training data**. It contains neither frozen eval
corpus: *The Time Machine* (PG 35, `datasets/eval/heldout.txt`) and
*A Christmas Carol* (PG 46, `datasets/eval/audit.txt`) were
deliberately excluded from the download batch, and the combined
file's SHA-256 differs from both pinned protocol hashes (the
toolchain also refuses, by hash, to train on either eval corpus).

## Notes

- WikiText-103 was attempted first (Salesforce S3 endpoint defunct;
  Hugging Face parquet/datasets-server routes unreliable from the
  build VM on 2026-12-26). Gutenberg plain text is the reliable real
  corpus today; WikiText remains a welcome addition when a clean
  mirror is reachable.
- Tokenisation note: BPE is trained on this corpus by the gen-0 run
  of the halving loop; expect the one-time tokeniser cost to be
  measured in minutes at this size.
