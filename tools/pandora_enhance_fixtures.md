# pandora_enhance — differential fixtures

Port: tools/pandora_enhance.cor (+ tools/enhance_data.cor,
the authored ATOM_GLOSSES / CHUNK_GLOSSES / LINKS tables
extracted mechanically from the Python original).
Original: tools/pandora_enhance.py (removed in this step).

## Method

Scratch fixture under /tmp/enh-fixture (never the live
tree): synthetic data/chunks.txt (19 chunks over two
sources plus adversarial headers), data/sources.txt,
probes.txt (10 rows: matches, ABSTAIN, websters-1913,
short row), eval/heldout.txt + eval/audit.txt (one planted
8-word shingle), and a stub API server on loopback port
19875 answering POST /v1/atom from recorded hits (four
terms with hits — multi-hit, missing synonyms key, empty
synonyms list — thirteen terms with empty hits).

The Python original hardcodes its paths, so the harness
ran a copy with exactly four literal substitutions,
recorded here: the DATA directory, the API base URL port
(18773 to 19875), the probes path, and the eval directory
path. No logic was changed. The port takes the same four
values from PANDORA_ENHANCE_DATA / PANDORA_ENHANCE_API_PORT
/ PANDORA_ENHANCE_PROBES / PANDORA_ENHANCE_EVALDIR, each
defaulting to the original's exact value.

Adversarial cases in the fixture data: a chunk header
whose source contains a pipe (CHUNK|88|a|12|34|5 parses
with source "a|12" under the original's regex backtracking,
f3 = 34); a header-shaped text line that is NOT a header
(a space inside the would-be source defeats the \S+ group,
so the line becomes chunk text); a duplicate chunk header
(text and meta overwritten by the later header); an empty
chunk; a header with trailing extra fields (the regex is
not end-anchored); a chunk absent from the sources file
(gate/source defaults title = id, era = "?").

## Result

PANDORA_ENHANCE FIXTURES: ALL IDENTICAL

- artefacts.jsonl: byte-identical (61 generated,
  56 admitted).
- rejected.jsonl: byte-identical (5 rejected: gate-b
  proper name, gate-c overlap at 0.31 / 0.40 / 0.55,
  gate-d eval shingle).
- stdout: byte-identical, including both
  collections.Counter reprs (most_common ordering).

Gate (a) is not exercised by the fixture: generated refs
are drawn from the loaded chunk ids and API atom ids by
construction, in the original as in the port, so an
unknown ref cannot occur on this path.

## Bugs caught by the differential path

1. The first port draft read the chunk header as three
   fields with a pipe-free source; the original's regex
   captures FOUR groups with a \S+ source that backtracks
   (see the pipe-in-source case above). The port's header
   scanner now reproduces the regex outcome exactly.
2. collections.Counter's repr orders by count descending
   (most_common), ties by first encounter — not by first
   encounter alone. The port's counter printer now sorts
   accordingly (this changed the "by type" line only;
   the store files were already identical).
3. Probe matching: when two probes match the same chunk,
   the original's dict assignment overwrites the focus
   text; the port's first draft kept the first focus.
   Fixed to assignment semantics.

Bounded substitutions are recorded in the port header
(env-overridable paths with the original values as
defaults; byte-wise text handling vs the original's
UTF-8 decode-with-replacement and Unicode whitespace;
API failure reported as a one-line message with exit 1
vs the original's traceback with exit 1).
