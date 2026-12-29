#!/bin/bash
# Cordon Seal — foundation proof run.
# Exercises issuance, engine verdicts, and the three tamper cases against
# real checkpoints, and logs everything to evidence/foundation-proof.log.
# Read-only against the source artefacts; the byte-flip case runs on a
# scratch COPY. See docs/v1/CORDON-SEAL.md §9.
set -u
WS=/root/cordon-seal-ws
SCRATCH=/root/cordon-seal-scratch
TOOL="python3 $WS/tools/seal/seal_tool.py"
ENG="python3 $WS/tools/seal/seal_engine.py"
REG=$WS/tools/seal/lineage_registry.json
SEALS=$WS/tools/seal/seals
FROZEN=/root/cordon-one-v1-frozen/s131072
GATE=/root/cordon-diagnosis/runs/v2gate/checkpoints/s2400
PV=/root/cordon-diagnosis/runs/atomic/ckpt/pv-l1-a1
mkdir -p "$SCRATCH" "$SEALS" "$WS/tools/seal/evidence"
# Log by direct redirection, not tee/process-substitution: a tee in a
# process substitution can lose its buffered tail when the script exits,
# and an evidence log with a missing tail is not evidence.
exec > "$WS/tools/seal/evidence/foundation-proof.log" 2>&1

echo "CORDON SEAL — FOUNDATION PROOF RUN"
date -u +"started: %Y-%m-%dT%H:%M:%SZ"
echo "artefacts (read-only sources):"
echo "  canonical candidate: $FROZEN"
echo "  experimental:        $GATE"
echo "  experimental:        $PV"

step() { echo; echo "=== $1 ==="; }
run() { echo "+ $*"; "$@"; echo "[exit=$?]"; }

step "1. Issue CANONICAL seal for frozen V1 s131072 (registry: canonical)"
run $TOOL issue --artefact "$FROZEN" --class canonical \
  --profile "$WS/tools/seal/profiles/s131072.profile.json" \
  --registry "$REG" --out "$SEALS/s131072.canonical.seal.json"

step "2. Engine check: s131072 + canonical seal -> expect SERVE (exit 0)"
run $ENG check --artefact "$FROZEN" --seal "$SEALS/s131072.canonical.seal.json" --registry "$REG"

step "3. Issue EXPERIMENTAL seal for gate checkpoint s2400 (registry: experimental)"
run $TOOL issue --artefact "$GATE" --class experimental \
  --profile "$WS/tools/seal/profiles/s2400.profile.json" \
  --registry "$REG" --out "$SEALS/s2400.experimental.seal.json"

step "4. Engine check: s2400 + experimental seal -> expect RESTRICTED (exit 2)"
run $ENG check --artefact "$GATE" --seal "$SEALS/s2400.experimental.seal.json" --registry "$REG"

step "5. TAMPER (a): copy s2400 to scratch; control check, then flip ONE byte in model.cinf"
rm -rf "$SCRATCH/s2400-copy"
cp -a "$GATE" "$SCRATCH/s2400-copy"
echo "-- control: engine check on the untouched copy -> expect RESTRICTED (exit 2)"
run $ENG check --artefact "$SCRATCH/s2400-copy" --seal "$SEALS/s2400.experimental.seal.json" --registry "$REG"
python3 - <<'EOF'
p = "/root/cordon-seal-scratch/s2400-copy/model.cinf"
with open(p, "r+b") as f:
    f.seek(1000003)
    b = f.read(1)
    f.seek(1000003)
    f.write(bytes([b[0] ^ 0xFF]))
print(f"flipped byte at offset 1000003 of model.cinf: {b.hex()} -> {bytes([b[0] ^ 0xFF]).hex()}")
EOF
echo "-- after the one-byte edit -> expect REFUSE / ARTEFACT_TAMPERED (exit 3)"
run $ENG check --artefact "$SCRATCH/s2400-copy" --seal "$SEALS/s2400.experimental.seal.json" --registry "$REG"

step "6. TAMPER (b): edit ONE field in a copy of the s2400 seal (the status banner)"
cp "$SEALS/s2400.experimental.seal.json" "$SCRATCH/edited.seal.json"
python3 - <<'EOF'
import json
p = "/root/cordon-seal-scratch/edited.seal.json"
with open(p) as f:
    seal = json.load(f)
old = seal["body"]["guardrails"]["presentation"]["status_banner"]
seal["body"]["guardrails"]["presentation"]["status_banner"] = "Cordon — fully proven, unrestricted"
with open(p, "w") as f:
    json.dump(seal, f, indent=2)
print(f"edited seal field guardrails.presentation.status_banner:\n  was: {old}\n  now: Cordon — fully proven, unrestricted")
EOF
echo "-- engine check of the ORIGINAL artefact against the edited seal -> expect REFUSE / SEAL_TAMPERED (exit 3)"
run $ENG check --artefact "$GATE" --seal "$SCRATCH/edited.seal.json" --registry "$REG"

step "7. TAMPER (c): canonical seal requested for EXPERIMENTAL checkpoints -> the TOOL must refuse"
echo "-- s2400 (gate FAIL; registry status: experimental)"
run $TOOL issue --artefact "$GATE" --class canonical \
  --profile "$WS/tools/seal/profiles/s2400.profile.json" \
  --registry "$REG" --out "$SCRATCH/should-never-exist.seal.json"
echo "-- pv-l1-a1 (advancement denied; registry status: experimental)"
run $TOOL issue --artefact "$PV" --class canonical \
  --profile "$WS/tools/seal/profiles/s2400.profile.json" \
  --registry "$REG" --out "$SCRATCH/should-never-exist-2.seal.json"
if [ -e "$SCRATCH/should-never-exist.seal.json" ] || [ -e "$SCRATCH/should-never-exist-2.seal.json" ]; then
  echo "!! A CANONICAL SEAL FILE WAS WRITTEN FOR AN EXPERIMENTAL ARTEFACT — PROOF FAILED"
else
  echo "confirmed: no canonical seal file exists for either experimental artefact"
fi

step "8. Engine check with NO seal -> expect REFUSE / NO_SEAL (exit 3)"
run $ENG check --artefact "$FROZEN" --seal "$SCRATCH/no-such-seal.json" --registry "$REG"

step "Cleanup scratch artefact copy (seal copies kept in the log above)"
rm -rf "$SCRATCH/s2400-copy"
date -u +"finished: %Y-%m-%dT%H:%M:%SZ"
echo "END OF PROOF RUN"
