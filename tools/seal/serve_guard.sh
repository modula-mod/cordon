#!/bin/bash
# Cordon Seal — serving guard for the Cordon One preview.
#
# Installed as the ExecStart of cordon-one.service (see
# docs/v1/CORDON-SEAL.md §11). Before the artefact is allowed to load,
# the guard runs the Seal engine against the artefact, its signed seal
# and the registry. Only a SERVE verdict (engine exit 0) starts the
# server. Any other verdict — RESTRICTED, REFUSE, engine error — is
# logged and the artefact is NOT served: the wrapper exits 0 without
# starting the server, so the unit goes inactive instead of entering a
# Restart=on-failure loop that would re-hash the artefact every few
# seconds; the refusal is on record in the guard log and the launcher
# log, and the preview's HTTP surface is down, which is the loud,
# honest state for an artefact that may not serve.
#
# The guard and the engine hold ONLY the pinned public verification
# key. The issuer private key is never present here: signing happens in
# the operator context (seal_tool.py; spec §7).
#
# Rollback (exact): restore the pre-seal unit and restart —
#   cp /srv/cordon-one/seal/cordon-one.service.pre-seal.bak \
#      /etc/systemd/system/cordon-one.service
#   systemctl daemon-reload && systemctl restart cordon-one.service
# The artefact, its seal and this directory are untouched by rollback;
# removing the wiring removes only the check.
set -u
SEAL_DIR=/srv/cordon-one/seal
STEP="${1:-90163}"
ARTEFACT="/srv/cordon-one/checkpoints/v1/s${STEP}"
SEAL_FILE="${SEAL_DIR}/s${STEP}.canonical.seal.json"
REGISTRY="${SEAL_DIR}/lineage_registry.json"
GUARD_LOG=/srv/cordon-one/logs/seal-guard.log
SERVER=/srv/cordon-one/build/cordon-one

ts="$(date -u +%Y-%m-%dT%H:%M:%SZ)"
out="$(python3 "${SEAL_DIR}/seal_engine.py" check \
  --artefact "${ARTEFACT}" --seal "${SEAL_FILE}" --registry "${REGISTRY}" 2>&1)"
code=$?
{
  echo "[$ts] step=${STEP} engine_exit=${code}"
  echo "$out"
} >> "${GUARD_LOG}"
echo "[seal-guard $ts] step=${STEP} engine_exit=${code} (full verdict: ${GUARD_LOG})"
if [ "${code}" -eq 0 ]; then
  exec "${SERVER}" "${STEP}"
fi
echo "[seal-guard $ts] REFUSAL — artefact NOT served (engine exit ${code}); see ${GUARD_LOG}"
exit 0
