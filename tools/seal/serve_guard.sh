#!/bin/bash
# Cordon Seal — serving guard v3 (verify-then-load) for the Cordon One preview.
#
# Installed as the ExecStart of cordon-one.service, which since v2 runs
# as the dedicated unprivileged account `cordon-serve` (see
# docs/v1/CORDON-SEAL.md §10, §12). The snapshot model is Andrei's
# (2026-12-30 00:06/00:17): the immutable snapshot is created by the
# AUTHORISED RELEASE PROCESS (tools/seal/release_snapshot.sh, root side,
# at release time) — root-owned, read-only, content-addressed by the
# manifest hash the signed seal binds. This guard, running unprivileged,
# can only VERIFY and LOAD that snapshot; it creates nothing in the
# serving path. The guard's pipeline, on every start:
#
#   1. LOCATE — read the manifest hash from the artefact's signed seal
#      and find the released snapshot at
#      /srv/cordon-one/verified/<manifest_sha256>. No snapshot, no
#      service: the release process has not published this artefact.
#   2. VERIFY — the Seal engine checks THE SNAPSHOT against its signed
#      seal and the registry. Any verdict other than SERVE (engine exit
#      0) is a refusal: the artefact is NOT served, the refusal is
#      logged, and the wrapper exits 0 so the unit goes inactive
#      instead of restart-looping (v1 semantics, unchanged).
#   3. BIND + SERVE — the server is exec'd inside a user+mount
#      namespace created by the dedicated launcher
#      (/srv/cordon-one/seal/bin/unshare — a root-owned copy of unshare
#      carrying the single scoped AppArmor profile
#      /etc/apparmor.d/seal-unshare; the global unprivileged-userns
#      restriction is NOT weakened) with the verified snapshot
#      bind-mounted READ-ONLY over the canonical artefact path. The
#      bytes the server loads through that path are the released
#      snapshot bytes: replacing the canonical artefact after release
#      has no effect on what is served, the snapshot is root-owned and
#      read-only so the serving account cannot modify it, and the
#      snapshot cannot be written through the serving mount.
#
# The guard and the engine hold ONLY the pinned public verification
# key. The issuer private key is never present here and is
# permission-unreachable from the serving account: signing happens in
# the operator context (seal_tool.py; spec §7).
#
# Rollback (exact) — return to the v1 wiring (root service, guard
# without byte binding):
#   cp /srv/cordon-one/seal/cordon-one.service.pre-v2.bak \
#      /etc/systemd/system/cordon-one.service
#   cp /srv/cordon-one/seal/seal_guard.sh.pre-v2.bak \
#      /srv/cordon-one/seal/seal_guard.sh
#   (restore ownership/permissions per
#    /srv/cordon-one/seal/pre-v2-permissions.txt: checkpoints/v1/private
#    and the s90163 artefact return to root:root 0700/0600)
#   systemctl daemon-reload && systemctl restart cordon-one.service
# The pre-seal (v0) rollback remains in the header of the v1 guard,
# kept at seal_guard.sh.pre-v2.bak.
set -u
SEAL_DIR=/srv/cordon-one/seal
STEP="${1:-90163}"
SRC="/srv/cordon-one/checkpoints/v1/s${STEP}"
SEAL_FILE="${SEAL_DIR}/s${STEP}.canonical.seal.json"
REGISTRY="${SEAL_DIR}/lineage_registry.json"
GUARD_LOG="${SEAL_GUARD_LOG:-/srv/cordon-one/logs/seal-guard.log}"
SERVER=/srv/cordon-one/build/cordon-one
WORKDIR=/srv/cordon-one
SNAP_ROOT=/srv/cordon-one/verified
LAUNCHER="${SEAL_DIR}/bin/unshare"

ts="$(date -u +%Y-%m-%dT%H:%M:%SZ)"

refuse() {
  echo "[seal-guard $ts] REFUSAL — artefact NOT served ($1); see ${GUARD_LOG}"
  exit 0
}

# --- stage 1: locate the released snapshot by content address -------------
MANIFEST="$(python3 -c 'import json,sys; print(json.load(open(sys.argv[1]))["body"]["artefact"]["manifest_sha256"])' "${SEAL_FILE}" 2>/dev/null)"
[ -n "${MANIFEST}" ] || refuse "cannot read manifest hash from seal ${SEAL_FILE}"
SNAP="${SNAP_ROOT}/${MANIFEST}"
if [ ! -d "${SNAP}" ]; then
  echo "[$ts] step=${STEP} stage=locate REFUSAL — no released snapshot for manifest ${MANIFEST} under ${SNAP_ROOT}" >> "${GUARD_LOG}"
  refuse "no released snapshot for manifest ${MANIFEST} — the release process has not published this artefact"
fi
echo "[$ts] step=${STEP} stage=locate snapshot=${SNAP}" >> "${GUARD_LOG}"

# --- stage 2: verify the snapshot ------------------------------------------
out="$(python3 "${SEAL_DIR}/seal_engine.py" check \
  --artefact "${SNAP}" --seal "${SEAL_FILE}" --registry "${REGISTRY}" 2>&1)"
code=$?
{
  echo "[$ts] step=${STEP} stage=verify-snapshot engine_exit=${code} snapshot=${SNAP}"
  echo "$out"
} >> "${GUARD_LOG}"
echo "[seal-guard $ts] step=${STEP} verify-snapshot engine_exit=${code} (full verdict: ${GUARD_LOG})"
[ "${code}" -eq 0 ] || refuse "snapshot verification failed, engine exit ${code}"

# --- stage 3: bind the verified snapshot over the load path and serve -----
echo "[seal-guard $ts] step=${STEP} SERVE — server loads the released snapshot (bind-mounted read-only over ${SRC})"
exec "${LAUNCHER}" --user --map-root-user --mount /bin/bash -c '
  set -e
  mount --make-rprivate /
  mount --bind "$1" "$2"
  mount -o remount,ro,bind "$2"
  cd "$3"
  exec "$4" "$5"
' seal-bind "${SNAP}" "${SRC}" "${WORKDIR}" "${SERVER}" "${STEP}"
