# pack (+ pack_lib) — differential fixtures

Ports: tools/pandora_compress/pack.cor with the shared
library tools/pandora_compress/pack_lib.cor.
Original: tools/pandora_compress/pack.py (removed in
this step).

## Method

Scratch fixture under /tmp/pack-fixture/src: six files
chosen to exercise the format edges — a small text file,
a zero-byte file, a file with no trailing newline, a
264,000-byte line-structured file (2 blocks at the
default 256 KiB block target), a binary file holding
every byte value 0-255 forty times, and a 300,001-byte
single-line file (the no-newline-in-window branch).
Both implementations packed the same spec list
(path:name arguments, the CLI's own format) at the
default block size and again at PCAPX_BLOCK=1000.
Verify was run cross-implementation (Python on the
port's pack, port on Python's pack); unpack trees were
compared against the source tree.

## Result

PACK FIXTURES: ALL IDENTICAL.

- Pack bytes byte-identical at both block sizes (the
  only stdout difference is the output filename, an
  invocation argument).
- Verify stdout byte-identical cross-implementation,
  ROUNDTRIP PASS both ways, exit 0.
- Unpack stdout identical; unpacked trees byte-equal
  to the sources, both implementations.

## Notes

- The frozen-eval refusal (sha256 prefixes 1fbc3321 /
  410064df) cannot be exercised without a sha256
  preimage; the refusal code path is a direct
  transcription and is recorded here as
  unexercised-by-construction.
- A spec argument without a colon crashes the original
  (ValueError, exit 1); the port exits 1 with a
  message. Exit codes match; failure stderr text does
  not (the standing crash-vs-message substitution,
  recorded in the pack_lib header).
- Reading via read_file and writing via write_file are
  byte-exact for arbitrary binary content, proven by
  the bin.dat round trip above.
