#!/usr/bin/env bash
# install_vps.sh — idempotent one-command installer/updater for Cordon One RC1.
#
#   sudo CHECKPOINT_SRC=/path/to/dir-with-rc1-checkpoints bash deploy/vps/install_vps.sh
#
# CHECKPOINT_SRC must contain cordon_one_core.cinf, cordon_one_binder.cinf and
# cordon_one_exec.cinf (defaults: <repo>/runs, then /workspace/cordon-inf/runs).
# The checkpoints are verified against runs/SHA256SUMS_ONE.txt and the pinned
# RC1 digests before anything is installed.
#
# Layout:
#   /opt/cordon-one/                 binary, gateway, shim, ./build/cordon, runs/ checkpoints (read-only)
#   /opt/cordon-one.previous/        previous install, kept for rollback
#   /var/lib/cordon-one/sessions/    durable CNOD Nodus memory + CINF sessions
#   /etc/systemd/system/cordon-one.service
#
# Test mode (no root, no systemd): set DESTDIR=/some/prefix and SKIP_SYSTEMD=1;
# files are staged under DESTDIR and the service is not touched.
set -euo pipefail

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(cd "$HERE/../.." && pwd)"
DESTDIR="${DESTDIR:-}"
PREFIX="${PREFIX:-/opt/cordon-one}"
STATE="${STATE_DIR:-/var/lib/cordon-one}"
SERVICE_USER="${SERVICE_USER:-cordon}"
SKIP_SYSTEMD="${SKIP_SYSTEMD:-0}"
PORT="${CORDON_PORT:-8080}"
export OMP_NUM_THREADS=1

log() { echo "[install_vps] $*"; }
die() { echo "[install_vps] ERROR: $*" >&2; exit 1; }

if [ -z "$DESTDIR" ] && [ "$(id -u)" != 0 ]; then die "run as root (sudo) or set DESTDIR for a staging install"; fi

# 1. Locate and verify frozen checkpoints (read-only on the source).
CKPT="${CHECKPOINT_SRC:-}"
if [ -z "$CKPT" ]; then
  for c in "$REPO/runs" /workspace/cordon-inf/runs; do
    if [ -f "$c/cordon_one_core.cinf" ]; then CKPT="$c"; break; fi
  done
fi
[ -n "$CKPT" ] || die "frozen RC1 checkpoints not found; set CHECKPOINT_SRC"
for f in cordon_one_core.cinf cordon_one_binder.cinf cordon_one_exec.cinf; do
  [ -f "$CKPT/$f" ] || die "missing $CKPT/$f"
done
STAGE_VERIFY="$(mktemp -d)"
trap 'rm -rf "$STAGE_VERIFY"' EXIT
mkdir -p "$STAGE_VERIFY/runs"
cp "$REPO/runs/SHA256SUMS_ONE.txt" "$STAGE_VERIFY/runs/"
for f in cordon_one_core.cinf cordon_one_binder.cinf cordon_one_exec.cinf; do cp "$CKPT/$f" "$STAGE_VERIFY/runs/$f"; done
bash "$HERE/verify_checkpoints.sh" "$STAGE_VERIFY" || die "checkpoint verification failed"
log "checkpoints verified from $CKPT"

# 2. Build from source and prove the compiler fixpoint.
cd "$REPO"
command -v g++ >/dev/null 2>&1 || command -v clang++ >/dev/null 2>&1 || die "g++ or clang++ (C++20) required"
command -v gcc >/dev/null 2>&1 || die "gcc required for the gateway and shim"
log "building self-hosted compiler (fixpoint check)"
sh bootstrap/build.sh > "$STAGE_VERIFY/build.log" 2>&1 || { cat "$STAGE_VERIFY/build.log"; die "compiler build failed"; }
grep -q 'FIXPOINT OK' "$STAGE_VERIFY/build.log" || die "compiler fixpoint not proven"
log "FIXPOINT OK: stage2 == stage3"
./build/cordon build inf/inf_core.cor inf/inf_memory.cor inf/inf_ckpt.cor inf/inf_data.cor inf/inf_exec.cor inf/inf_collab.cor \
  one/one_nodus.cor one/one_data.cor one/one_train.cor one/one_pointer.cor one/one_engine.cor one/one_server.cor \
  one/one_eval.cor one/one_cli.cor -o build/cordon-one >/dev/null || die "cordon-one build failed"
gcc -O2 -Wall -o build/cordon-one-gateway deploy/vps/cordon_one_gateway.c || die "gateway build failed"
gcc -shared -fPIC -O2 -Wall -o build/cordon_one_redirect.so deploy/vps/cordon_one_redirect.c -ldl || die "shim build failed"
log "built cordon-one, gateway and redirect shim"

# 3. Service user.
if [ -z "$DESTDIR" ] && ! id -u "$SERVICE_USER" >/dev/null 2>&1; then
  useradd --system --home-dir "$STATE" --no-create-home --shell /usr/sbin/nologin "$SERVICE_USER"
  log "created system user $SERVICE_USER"
fi

# 4. Stage the new install next to the target, then swap (keeps previous).
TARGET="$DESTDIR$PREFIX"
NEW="$TARGET.new.$$"
rm -rf "$NEW"
mkdir -p "$NEW/bin" "$NEW/lib" "$NEW/build" "$NEW/runs" "$NEW/docs" "$NEW/deploy/vps"
install -m 0755 build/cordon-one "$NEW/bin/cordon-one"
install -m 0755 build/cordon "$NEW/build/cordon"
install -m 0755 build/cordon-one-gateway "$NEW/bin/cordon-one-gateway"
install -m 0644 build/cordon_one_redirect.so "$NEW/lib/cordon_one_redirect.so"
for s in cordon-one-launch.sh verify_checkpoints.sh healthcheck.sh backup_state.sh restore_state.sh; do
  install -m 0755 "deploy/vps/$s" "$NEW/bin/$s"
done
install -m 0644 runs/SHA256SUMS_ONE.txt "$NEW/runs/SHA256SUMS_ONE.txt"
for f in cordon_one_core.cinf cordon_one_binder.cinf cordon_one_exec.cinf; do
  install -m 0444 "$CKPT/$f" "$NEW/runs/$f"
done
install -m 0644 deploy/vps/cordon-one.service "$NEW/deploy/vps/cordon-one.service"
install -m 0644 deploy/vps/Caddyfile.example deploy/vps/nginx-cordon-one.conf.example "$NEW/deploy/vps/"
[ -f docs/VPS-DEPLOY.md ] && install -m 0644 docs/VPS-DEPLOY.md "$NEW/docs/VPS-DEPLOY.md"
bash "$NEW/bin/verify_checkpoints.sh" "$NEW" >/dev/null || die "installed checkpoint verification failed"

if [ -d "$TARGET" ]; then
  rm -rf "$TARGET.previous"
  mv "$TARGET" "$TARGET.previous"
  log "previous install kept at $TARGET.previous"
fi
mv "$NEW" "$TARGET"
chmod -R a+rX "$TARGET"
log "installed $TARGET"

# 5. Durable state directory (never wiped by updates).
install -d -m 0750 "$DESTDIR$STATE" "$DESTDIR$STATE/sessions"
if [ -z "$DESTDIR" ]; then chown -R "$SERVICE_USER:$SERVICE_USER" "$STATE"; fi
log "state directory $DESTDIR$STATE ready"

# 6. systemd unit.
if [ "$SKIP_SYSTEMD" = 1 ] || [ -n "$DESTDIR" ]; then
  install -d "$DESTDIR/etc/systemd/system"
  install -m 0644 deploy/vps/cordon-one.service "$DESTDIR/etc/systemd/system/cordon-one.service"
  log "staged unit at $DESTDIR/etc/systemd/system/cordon-one.service (systemd not touched)"
  exit 0
fi
install -m 0644 deploy/vps/cordon-one.service /etc/systemd/system/cordon-one.service
systemd-analyze verify /etc/systemd/system/cordon-one.service || log "systemd-analyze reported warnings (see above)"
systemctl daemon-reload
systemctl enable cordon-one.service >/dev/null
systemctl restart cordon-one.service
log "cordon-one.service enabled and (re)started"

# 7. Post-deploy health check.
for _ in $(seq 1 120); do
  curl -fsS -o /dev/null "http://127.0.0.1:$PORT/health" 2>/dev/null && break
  sleep 0.5
done
if ! systemctl is-active --quiet cordon-one.service; then
  journalctl -u cordon-one.service -n 50 --no-pager || true
  die "service is not active"
fi
bash "$TARGET/bin/healthcheck.sh" "http://127.0.0.1:$PORT"
log "done. API on 127.0.0.1:$PORT (put a TLS reverse proxy in front; see docs/VPS-DEPLOY.md)"
