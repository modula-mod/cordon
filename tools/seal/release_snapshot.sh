#!/bin/bash
# Cordon Seal — release snapshot publisher (OPERATOR / ROOT SIDE ONLY).
#
# Andrei's snapshot model (2026-12-30 00:17): the immutable snapshot the
# server loads is created by the authorised release process — root side,
# at release time — never by the serving path. The snapshot is:
#
#   * ROOT-OWNED and READ-ONLY (dirs 0550, files 0440, group
#     cordon-serve read/traverse only): the serving account can read it
#     and can never create, replace or modify it.
#   * CONTENT-ADDRESSED: its directory name is the artefact manifest
#     hash the signed seal binds (body.artefact.manifest_sha256), so
#     the snapshot's identity IS the seal's identity for the artefact.
#   * VERIFIED TWICE: the source artefact must pass the Seal engine
#     (SERVE) before copying, and the frozen copy must pass it again
#     before it is moved into place.
#
# The serving guard (serve_guard.sh) only verifies and loads the
# snapshot found at /srv/cordon-one/verified/<manifest_sha256>.
#
# Usage: release_snapshot.sh [step]        (default step 90163)
# Idempotent: an existing snapshot for the seal's manifest is verified
# and reported, never recreated.
set -eu
SEAL_DIR=/srv/cordon-one/seal
STEP="${1:-90163}"
SRC="/srv/cordon-one/checkpoints/v1/s${STEP}"
SEAL_FILE="${SEAL_DIR}/s${STEP}.canonical.seal.json"
REGISTRY="${SEAL_DIR}/lineage_registry.json"
SNAP_ROOT=/srv/cordon-one/verified
ENGINE="${SEAL_DIR}/seal_engine.py"

[ "$(id -u)" -eq 0 ] || { echo "release_snapshot: must run as root (operator side)" >&2; exit 1; }

MANIFEST="$(python3 -c 'import json,sys; print(json.load(open(sys.argv[1]))["body"]["artefact"]["manifest_sha256"])' "${SEAL_FILE}")"
DEST="${SNAP_ROOT}/${MANIFEST}"

echo "[release] step=${STEP} manifest=${MANIFEST}"

# 1. The source artefact must verify (SERVE) before anything is copied.
python3 "${ENGINE}" check --artefact "${SRC}" --seal "${SEAL_FILE}" --registry "${REGISTRY}" > /dev/null
echo "[release] source verified (SERVE): ${SRC}"

if [ -d "${DEST}" ]; then
  python3 "${ENGINE}" check --artefact "${DEST}" --seal "${SEAL_FILE}" --registry "${REGISTRY}" > /dev/null
  echo "[release] snapshot already published and verified: ${DEST}"
  exit 0
fi

# 2. Copy to a staging directory, verify the copy, freeze, move into place.
mkdir -p "${SNAP_ROOT}"
TMP="${SNAP_ROOT}/.staging.${MANIFEST}.$$"
mkdir -p "${TMP}"
cp -a "${SRC}/." "${TMP}/"
python3 "${ENGINE}" check --artefact "${TMP}" --seal "${SEAL_FILE}" --registry "${REGISTRY}" > /dev/null
echo "[release] staged copy verified (SERVE): ${TMP}"
chown -R root:cordon-serve "${TMP}"
find "${TMP}" -type d -exec chmod 0550 {} +
find "${TMP}" -type f -exec chmod 0440 {} +
mv "${TMP}" "${DEST}"
echo "[release] snapshot published: ${DEST} (root-owned, read-only, content-addressed)"
