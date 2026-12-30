#!/bin/sh
# propose.sh — the Cordon Code proposal step (milestone pipeline).
#
# Takes a target file and a unified diff authored by the generator
# (see the evidence pack's provenance record), verifies the diff
# applies cleanly to a pristine copy of the target, applies it
# there, and records hashes. The original file is never touched;
# the candidate lives only in the output directory until a human
# approves it.
#
# Usage: propose.sh <target-file> <patch.diff> <outdir> <rel-path>
#   <rel-path> is the target's path inside its repo (the a/ b/
#   prefix of the diff), e.g. tools/webgate.cor.
# Writes: <outdir>/pristine/<rel-path>, <outdir>/candidate/<rel-path>,
#         <outdir>/provenance.txt
# Exit: 0 applied; 5 diff does not apply cleanly.
set -eu

target="$1"; diff="$2"; out="$3"; rel="$4"
mkdir -p "$out/pristine/$(dirname "$rel")" "$out/candidate/$(dirname "$rel")"
cp "$target" "$out/pristine/$rel"
cp "$target" "$out/candidate/$rel"

before=$(sha256sum "$target" | cut -d' ' -f1)
(cd "$out/candidate" && git apply --check -p1 "$diff") || {
    echo "propose: diff does not apply cleanly" >&2; exit 5; }
(cd "$out/candidate" && git apply -p1 "$diff")
after=$(sha256sum "$out/candidate/$rel" | cut -d' ' -f1)

{
    echo "target: $rel"
    echo "base_sha256: $before"
    echo "candidate_sha256: $after"
    echo "diff: $diff"
    echo "diff_sha256: $(sha256sum "$diff" | cut -d' ' -f1)"
} > "$out/provenance.txt"
echo "proposed candidate: $out/candidate/$rel"
