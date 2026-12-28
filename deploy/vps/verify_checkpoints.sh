#!/usr/bin/env bash
# verify_checkpoints.sh [ROOT] — refuse to boot unless all three frozen Cordon One
# RC1 checkpoints match runs/SHA256SUMS_ONE.txt (and the manifest pins the
# canonical RC1 digests). Used as ExecStartPre in cordon-one.service.
set -euo pipefail
ROOT="${1:-/opt/cordon-one}"
cd "$ROOT"
MANIFEST=runs/SHA256SUMS_ONE.txt
[ -f "$MANIFEST" ] || { echo "verify_checkpoints: missing $ROOT/$MANIFEST" >&2; exit 1; }

# Canonical frozen RC1 digests (baseline 49f88ec).
declare -A PINNED=(
  [runs/cordon_one_core.cinf]=c2a6e51450e0e08209514894182a6cefbd31f635e1f55897a4890400fdb25d56
  [runs/cordon_one_binder.cinf]=697db05c7c985b2250a9e970f3dba0c49dcb0ff14afa9c9ea0cf90bc9cd4b51a
  [runs/cordon_one_exec.cinf]=20d191969de4f3d865a704d0c940c1c25d9771d1ca9e7513ca7e841a658f7490
)
for f in "${!PINNED[@]}"; do
  want="${PINNED[$f]}"
  grep -q "^${want}  ${f}\$" "$MANIFEST" || { echo "verify_checkpoints: manifest does not pin RC1 digest for $f" >&2; exit 1; }
  [ -f "$f" ] || { echo "verify_checkpoints: missing $ROOT/$f" >&2; exit 1; }
  got="$(sha256sum "$f" | awk '{print $1}')"
  [ "$got" = "$want" ] || { echo "verify_checkpoints: SHA-256 mismatch for $f (got $got)" >&2; exit 1; }
done
sha256sum -c --strict "$MANIFEST"
echo "verify_checkpoints: all three frozen RC1 checkpoints verified"
