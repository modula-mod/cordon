# pack_report — differential fixtures

Port: tools/pandora_compress/pack_report.cor.
Original: tools/pandora_compress/pack_report.py
(removed in this step).

## Method

The packs produced by the pack fixture (see
pack_fixtures.md): the small-block pack (no zero-size
entries) and the default pack (which contains the
zero-byte empty.txt).

## Result

PACK_REPORT FIXTURES: ALL IDENTICAL on every input
the original survives.

- Small-block pack: stdout byte-identical, exit 0.
- Default pack: the original crashes with
  ZeroDivisionError on the zero-size entry (exit 1)
  after printing the pack header and the entries
  before empty.txt; the port prints the identical
  stdout prefix and exits 1 with a one-line message.
  Exit codes match; the crash-vs-message difference
  is the standing substitution, recorded in the port
  header.
