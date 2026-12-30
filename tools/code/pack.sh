#!/bin/sh
# pack.sh — copy a verify run's artefacts into an evidence-pack
# directory (the pack's narrative sections are authored alongside).
# Usage: pack.sh <workdir> <packdir>
set -eu
W="$1"; P="$2"
mkdir -p "$P/artefacts"
cp "$W"/SUMMARY.txt "$P/artefacts/" 2>/dev/null || true
cp "$W"/*.log "$P/artefacts/" 2>/dev/null || true
cp "$W"/ext_clk.cor "$W"/ext_c3.cor "$P/artefacts/" 2>/dev/null || true
echo "artefacts copied to $P/artefacts"
