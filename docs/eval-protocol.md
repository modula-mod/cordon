# Evaluation protocol — evalproto-1 (frozen)

Scores are only comparable when everything about the measurement is
fixed. This protocol fixes all of it; any change means a new
protocol id and scores that must not be compared across the change.

- **Dataset**: `datasets/eval/heldout.txt` — *The Time Machine*
  (H. G. Wells), prepared by `tools/dataset.cor`, 181,190 bytes,
  sha256 `1fbc3321289f431c99283269178bce937138c01431d038c5d7f615276b88329a`.
  It is never trained on, never appended to any pool, and never
  edited. If it ever changes, its hash changes and every comparison
  under this protocol is void.
- **Audit set**: `datasets/eval/audit.txt` — *A Christmas Carol*,
  160,794 bytes, sha256
  `410064dfe75c5573cea682c98437f689fb12fc098b57953b226d0b53ae585335`.
  Reserved for periodic independent audits only; never used for
  promotion decisions (repeated selection against one set can
  overfit the set itself).
- **Preprocessing**: the dataset tool's cleaning rules, and nothing
  else (Gutenberg wrapper cut, CRLF→LF, printable ASCII kept,
  newline runs collapsed).
- **Tokenization**: each checkpoint's own recorded BPE merges (the
  tokenizer is part of the model artifact).
- **Scoring**: mean cross-entropy over held-out windows — windows
  starting at token positions that are multiples of 9 in the
  tokenized eval corpus, at the checkpoint's recorded sequence
  length; computed by `lm_eval_ckpt` via `govern evaluate`.
- **Aggregation**: a single scalar (the mean above). Promotion
  requires a strictly lower score than the currently promoted
  model's score **under this same protocol**.
- **Binding**: every governance record carries `protocol=evalproto-1`
  and the eval dataset's `data_sha`, and the promotion signature
  (HMAC) covers both — a score produced under any other protocol or
  dataset cannot be promoted under this one's name.
