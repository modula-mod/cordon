#!/bin/sh
# Build the GENERATION engine tool with the repo toolchain.
# The tool is a standalone Cordon program (compiler builtins only:
# read_bytes/write_bytes/args/f64_bits/pow), so no bundle is needed.
# Run from the repo root:  tools/density/build.sh [cordon-binary] [output]
set -e
CORDON_BIN="${1:-build/cordon}"
OUT="${2:-build/generation}"
"$CORDON_BIN" build tools/density/generation.cor -o "$OUT"
echo "built $OUT"
