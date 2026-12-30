# latstats fixtures — differential evidence (Language Programme Phase D)

Port: tools/pandora_compress/latstats.py to
tools/pandora_compress/latstats.cor
(built on runtime/json.cor and tools/pyfmt.cor).
Build:

    ./build/cordon build runtime/json.cor tools/pyfmt.cor       tools/pandora_compress/latstats.cor -o build/latstats

Differential (harness run 2026-12-30 in /tmp/fx_lat on the
VPS; the Python original and the compiled port ran on the
same input files and their stdout bytes and exit codes were
compared with cmp). Six cases:

- a.jsonl — 10 values, unsorted, mixed int/float JSON
  literals, ties, and %.3f rounding stress values (2.675,
  1.2345, 0.0005, 99.999).
- a.jsonl b.jsonl — two input files concatenated in argv
  order (n=11).
- b.jsonl alone — n=1 (percentile index clamps to 0).
- c.jsonl — 100 values from a seeded generator
  (random.seed(20261230), uniform in [0, 250), 4 decimals).
- d.jsonl — a single line with NO trailing newline.
- a.jsonl c.jsonl — n=110 across two files.

Every case produced byte-identical stdout and the same exit
code (0): LATSTATS FIXTURES: ALL IDENTICAL.

Bounded substitutions: none. The n == 0 case crashes the
Python original (IndexError on vals[-1]) and a missing or
malformed input line raises there; both are outside the
fixture domain and are recorded in the port header.
