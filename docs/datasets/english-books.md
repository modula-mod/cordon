# Dataset card — english-books (v1)

Prepared corpora live in `datasets/prepared/`. Raw downloads live in
`datasets/raw/`. Preparation is done by the toolchain itself
(`tools/dataset.cor`): Gutenberg header/footer cut at the markers,
CRLF→LF, non-printable bytes dropped (tabs→spaces), 3+ newlines
collapsed to 2. Case and punctuation preserved.

| file | source | licence | raw bytes | prepared bytes | prepared sha256 |
|---|---|---|---|---|---|
| shakespeare.txt | Tiny Shakespeare (Karpathy char-rnn mirror) — Shakespeare's works | public domain | 1,115,394 | 1,115,392 | 5aef21ba34405f9e6270c514ade5a6a950ed64a5786fc1bde5c5c6bdd027defa |
| alice.txt | Project Gutenberg #11, Alice's Adventures in Wonderland (Carroll, 1865) | public domain | 174,311 | 142,962 | c2aa2801ceb9910e51840be79651bb6c91223551349099321d453deb77a85653 |
| sherlock.txt | Project Gutenberg #1661, The Adventures of Sherlock Holmes (Doyle, 1892) | public domain | 607,606 | 562,081 | dc37b465bc33a729ba6d7e56e7043c115d1527cd4deb4571dcfd9fee9fe5f0ad |
| pride.txt | Project Gutenberg #1342, Pride and Prejudice (Austen, 1813) | public domain | 772,479 | 732,750 | b8268a9e5cc868fd69cb151c1a703b25bcc5a9d3113a07eff39ffd7a58d69e74 |
| **english-books.txt** | concatenation of the four above, in that order | public domain | 2,669,790 | **2,553,185** | 77655c897885ad0491803d1798c2564334537b71c50f6b1b75e14643109e56bb |

Rules that apply to every dataset in this repo (from the charter):
public-domain or clearly licensed sources only; the card records the
source, licence, sizes and hashes; preparation steps are the ones in
`tools/dataset.cor` and nothing else; no third-party model weights are
ever involved — datasets are *text*, the models are trained from
scratch by Cordon.
