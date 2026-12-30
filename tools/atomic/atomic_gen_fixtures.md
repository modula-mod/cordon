# atomic_gen fixtures — differential evidence (Language Programme Phase B)

Port: `tools/atomic/atomic_gen.py` → `tools/atomic/atomic_gen.cor`
(+ `tools/atomic/atomic_lib.cor`). Build:

```
./build/cordon build runtime/json.cor tools/certification/pyrandom.cor \
  tools/pyfmt.cor tools/ace/ace_shape.cor tools/ace/ace_genlib.cor \
  tools/atomic/pv_words.cor tools/atomic/atomic_lib.cor \
  tools/atomic/atomic_gen.cor -o build/atomic_gen
```

CLI mirrored from source: `pool|genset OP LEVEL N SEED OUT
[--exclude F] [--gen-names]`, `verify FILE`.

Differential (scripts `/tmp/fx8_diff.sh`, `/tmp/fx8_seal.sh`, run
2026-12-30):

- Synthetic matrix: for every op (pv, cmp, carry, borrow, muld,
  chain) × levels 1–3 — pool (n=60, seed 424242), genset (n=40, seed
  777), genset --gen-names; genset --exclude against the pv L1 pool;
  operand-cap runs (pv L1 n=5000 → 180, muld L1 n=5000 → 620);
  verify over the generated sets and over a corrupted set (expected
  field rewritten: both print `VERIFY FAIL carry carry_l1_col: carry
  closed-form` + `verified 5 items, 1 failures`, exit 1). Generated
  files, stdout, stderr and exit codes byte-identical throughout.
- Sealed estate (READ-ONLY): `verify` run by both implementations
  over every file in `/root/cordon-diagnosis/runs/atomic/pools/` and
  `sets/` — outputs identical for all files.
- **Sealed re-derivation (the binding condition)**: all 17 pools
  (n=900, seed 31000+idx) and all 17 gen sets (n=60, seed 77000+idx,
  --exclude pool, --gen-names), idx over atomic_drive's OPS order,
  regenerated with the port alone; sha256 matches `SEAL.txt` for
  **34/34** files.

Real bug the differential caught: the pv `assemble` think trace —
Python's template appends "." to the joined steps AND the sentence
adds its own period (`Add the parts: 60 + 1 = 61.. The number is
61.`); the port initially emitted a single period. Fixed in
atomic_lib.cor and re-proven by the full matrix + seal run.

Bounded differences (Phase A class, recorded in the port header):
argparse usage text is the port's own (exit 2 preserved);
SystemExit(string) becomes the same string on stderr with exit 1; a
params record without an op tag aborts exit 1 where Python raises
ValueError; the pv-asm malformed-token path returns "pv asm parts"
where Python would raise.
