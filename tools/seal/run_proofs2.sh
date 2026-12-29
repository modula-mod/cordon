#!/bin/bash
# Cordon Seal — SIGNED proof run (v1: Ed25519 signing + authority attacks).
# Exercises signed issuance, engine verdicts, the foundation's three
# tamper cases, and Andrei's authority attack: a seal whose body AND
# digest were consistently rewritten after signing; a seal signed by an
# untrusted key; an unsigned (cordon-seal/1) seal; and a revocation
# exercise (the issuer key revoked in a scratch registry).
# Logs to evidence/signed-proof.log. Read-only against source artefacts;
# destructive cases run on scratch copies. See docs/v1/CORDON-SEAL.md §9.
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
LIVE=/srv/cordon-one/checkpoints/v1/s90163
mkdir -p "$SCRATCH" "$SEALS" "$WS/tools/seal/evidence"
# Log by direct redirection (a tee in a process substitution can lose
# its buffered tail; an evidence log with a missing tail is not evidence).
exec > "$WS/tools/seal/evidence/signed-proof.log" 2>&1

echo "CORDON SEAL — SIGNED PROOF RUN (Ed25519 signing, authority attacks)"
date -u +"started: %Y-%m-%dT%H:%M:%SZ"
echo "artefacts (read-only sources):"
echo "  canonical:    $FROZEN (s131072)"
echo "  canonical:    $LIVE (s90163, the served preview checkpoint)"
echo "  experimental: $GATE (s2400)"
echo "  experimental: $PV (pv-l1-a1)"

step() { echo; echo "=== $1 ==="; }
run() { echo "+ $*"; "$@"; echo "[exit=$?]"; }

step "0. Preserve the unsigned cordon-seal/1 foundation seals as specimens"
cp "$SEALS/s131072.canonical.seal.json" "$SCRATCH/s131072.unsigned-v1.seal.json"
cp "$SEALS/s2400.experimental.seal.json" "$SCRATCH/s2400.unsigned-v1.seal.json"
echo "copied to $SCRATCH (unsigned specimens for step 9)"

step "1. Issue SIGNED canonical seal for frozen V1 s131072 (registry: canonical)"
run $TOOL issue --artefact "$FROZEN" --class canonical \
  --profile "$WS/tools/seal/profiles/s131072.profile.json" \
  --registry "$REG" --out "$SEALS/s131072.canonical.seal.json"

step "2. Engine check: s131072 + signed canonical seal -> expect SERVE (exit 0)"
run $ENG check --artefact "$FROZEN" --seal "$SEALS/s131072.canonical.seal.json" --registry "$REG"

step "3. Issue SIGNED experimental seal for gate checkpoint s2400 (registry: experimental)"
run $TOOL issue --artefact "$GATE" --class experimental \
  --profile "$WS/tools/seal/profiles/s2400.profile.json" \
  --registry "$REG" --out "$SEALS/s2400.experimental.seal.json"

step "4. Engine check: s2400 + signed experimental seal -> expect RESTRICTED (exit 2)"
run $ENG check --artefact "$GATE" --seal "$SEALS/s2400.experimental.seal.json" --registry "$REG"

step "5. Issue SIGNED canonical seal for the SERVED checkpoint s90163 (registry: canonical)"
run $TOOL issue --artefact "$LIVE" --class canonical \
  --profile "$WS/tools/seal/profiles/s90163.profile.json" \
  --registry "$REG" --out "$SEALS/s90163.canonical.seal.json"

step "6. Engine check: s90163 (live artefact) + signed canonical seal -> expect SERVE (exit 0)"
run $ENG check --artefact "$LIVE" --seal "$SEALS/s90163.canonical.seal.json" --registry "$REG"

step "7. TAMPER (a): copy s2400 to scratch; control check, then flip ONE byte in model.cinf"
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

step "8. TAMPER (b): edit ONE field in a copy of the signed s2400 seal (digest left stale)"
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
echo "-- engine check -> expect REFUSE / SEAL_TAMPERED (exit 3)"
run $ENG check --artefact "$GATE" --seal "$SCRATCH/edited.seal.json" --registry "$REG"

step "9. AUTHORITY (d): rewrite the seal body AND recompute its digest consistently (Andrei's attack)"
cp "$SEALS/s2400.experimental.seal.json" "$SCRATCH/rewritten.seal.json"
python3 - <<'EOF'
import hashlib, json
p = "/root/cordon-seal-scratch/rewritten.seal.json"
with open(p) as f:
    seal = json.load(f)
seal["body"]["guardrails"]["presentation"]["status_banner"] = "Cordon — fully proven, unrestricted"
canon = json.dumps(seal["body"], sort_keys=True, separators=(",", ":"), ensure_ascii=False).encode()
seal["seal_id"] = hashlib.sha256(canon).hexdigest()
with open(p, "w") as f:
    json.dump(seal, f, indent=2)
print("attacker rewrote the body and recomputed seal_id consistently;")
print("the hash chain is internally perfect — only the signature can catch this.")
print("new (attacker-computed) seal_id:", seal["seal_id"])
EOF
echo "-- engine check -> expect REFUSE / SIGNATURE_INVALID (exit 3)"
run $ENG check --artefact "$GATE" --seal "$SCRATCH/rewritten.seal.json" --registry "$REG"

step "10. AUTHORITY (e): seals signed by an UNTRUSTED key"
python3 - <<'EOF'
import base64, hashlib, json
from cryptography.hazmat.primitives.asymmetric.ed25519 import Ed25519PrivateKey
from cryptography.hazmat.primitives import serialization

src = "/root/cordon-seal-ws/tools/seal/seals/s2400.experimental.seal.json"
with open(src) as f:
    seal = json.load(f)
body = seal["body"]
canon = json.dumps(body, sort_keys=True, separators=(",", ":"), ensure_ascii=False).encode()

attacker = Ed25519PrivateKey.generate()
raw = attacker.public_key().public_bytes(serialization.Encoding.Raw, serialization.PublicFormat.Raw)
attacker_id = hashlib.sha256(raw).hexdigest()
sig = base64.b64encode(attacker.sign(canon)).decode()

# (e1) attacker signature presented under the REAL issuer's key_id
forged1 = {"seal_id": seal["seal_id"], "body": body,
           "signature": {"algorithm": "Ed25519",
                         "key_id": "6853ebf898f00d55b5e211e174baa258593106752d784ce0fbd822fb09edfed3",
                         "value": sig}}
with open("/root/cordon-seal-scratch/forged-real-keyid.seal.json", "w") as f:
    json.dump(forged1, f, indent=2)
# (e2) attacker signature under the ATTACKER's own key_id
forged2 = {"seal_id": seal["seal_id"], "body": body,
           "signature": {"algorithm": "Ed25519", "key_id": attacker_id, "value": sig}}
with open("/root/cordon-seal-scratch/forged-own-keyid.seal.json", "w") as f:
    json.dump(forged2, f, indent=2)
print("forged two seals with an attacker keypair generated in scratch:")
print("  (e1) signature by attacker key, labelled with the real key_id")
print("  (e2) signature by attacker key, labelled with the attacker's key_id", attacker_id)
EOF
echo "-- (e1) -> expect REFUSE / SIGNATURE_INVALID (exit 3)"
run $ENG check --artefact "$GATE" --seal "$SCRATCH/forged-real-keyid.seal.json" --registry "$REG"
echo "-- (e2) -> expect REFUSE / SIGNATURE_UNTRUSTED_KEY (exit 3)"
run $ENG check --artefact "$GATE" --seal "$SCRATCH/forged-own-keyid.seal.json" --registry "$REG"

step "11. UNSIGNED foundation seal (cordon-seal/1) -> expect REFUSE / SIGNATURE_MISSING (exit 3)"
run $ENG check --artefact "$FROZEN" --seal "$SCRATCH/s131072.unsigned-v1.seal.json" --registry "$REG"

step "12. TAMPER (c): canonical seal requested for EXPERIMENTAL checkpoints -> the TOOL must refuse"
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

step "13. REVOCATION exercise: the issuer key revoked in a SCRATCH registry"
python3 - <<'EOF'
import json
src = "/root/cordon-seal-ws/tools/seal/lineage_registry.json"
with open(src) as f:
    reg = json.load(f)
kid = "6853ebf898f00d55b5e211e174baa258593106752d784ce0fbd822fb09edfed3"
reg.setdefault("revoked_key_ids", []).append(kid)
with open("/root/cordon-seal-scratch/registry-key-revoked.json", "w") as f:
    json.dump(reg, f, indent=2)
print("scratch registry written with revoked_key_ids =", [kid])
print("the seal, the artefact and the signature are all untouched and valid;")
print("only the key's standing changed.")
EOF
echo "-- engine check of the VALID signed s131072 seal under the revoked-key registry -> expect REFUSE / KEY_REVOKED (exit 3)"
run $ENG check --artefact "$FROZEN" --seal "$SEALS/s131072.canonical.seal.json" --registry "$SCRATCH/registry-key-revoked.json"

step "14. Engine check with NO seal -> expect REFUSE / NO_SEAL (exit 3)"
run $ENG check --artefact "$FROZEN" --seal "$SCRATCH/no-such-seal.json" --registry "$REG"

step "Cleanup scratch artefact copy (specimens and forged seals kept in scratch, logged above)"
rm -rf "$SCRATCH/s2400-copy"
date -u +"finished: %Y-%m-%dT%H:%M:%SZ"
echo "END OF PROOF RUN"
