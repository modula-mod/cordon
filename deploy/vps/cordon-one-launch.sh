#!/usr/bin/env bash
# cordon-one-launch.sh — supervised launcher for Cordon One RC1 on a VPS.
#
# Starts the frozen RC1 backend (`cordon-one serve`) on 127.0.0.1:<backend port>
# under the loopback/state redirect shim, then the loopback gateway on
# 127.0.0.1:<port> which adds /chat, /memory and /status. If either process
# exits, both are stopped and the launcher exits non-zero so systemd
# (Restart=on-failure) restarts the pair. SIGTERM/SIGINT shut down cleanly.
#
# Environment (defaults match cordon-one.service):
#   CORDON_ROOT          install root holding build/cordon, runs/ checkpoints   [/opt/cordon-one]
#   CORDON_STATE_DIR     durable Nodus/session state                            [/var/lib/cordon-one]
#   CORDON_PORT          public loopback port of the gateway                   [8080]
#   CORDON_BACKEND_PORT  internal loopback port of the RC1 backend             [8081]
#   CORDON_MAX_BODY      gateway request-size cap in bytes                     [65536]
#   CORDON_API_TOKEN     optional bearer token enforced by the gateway         [unset]
set -euo pipefail

ROOT="${CORDON_ROOT:-/opt/cordon-one}"
export CORDON_STATE_DIR="${CORDON_STATE_DIR:-/var/lib/cordon-one}"
PORT="${CORDON_PORT:-8080}"
BACKEND_PORT="${CORDON_BACKEND_PORT:-8081}"
MAX_BODY="${CORDON_MAX_BODY:-65536}"
BIN="${CORDON_BIN:-$ROOT/bin/cordon-one}"
GATEWAY="${CORDON_GATEWAY:-$ROOT/bin/cordon-one-gateway}"
SHIM="${CORDON_SHIM:-$ROOT/lib/cordon_one_redirect.so}"
export OMP_NUM_THREADS="${OMP_NUM_THREADS:-1}"

for f in "$BIN" "$GATEWAY" "$SHIM" "$ROOT/build/cordon"; do
  [ -e "$f" ] || { echo "launcher: missing $f" >&2; exit 1; }
done
mkdir -p "$CORDON_STATE_DIR/sessions"

# The RC1 backend loads runs/cordon_one_{core,binder,exec}.cinf relative to cwd,
# and sandboxed .cor execution compiles with ./build/cordon relative to cwd.
cd "$ROOT"

backend_pid=""; gateway_pid=""
shutdown() {
  trap - TERM INT
  # Persist the live Nodus memory + stream state so a restart/reboot loses nothing.
  if [ -n "$backend_pid" ] && kill -0 "$backend_pid" 2>/dev/null; then
    curl -fsS -m 30 -o /dev/null -X POST -H 'Content-Type: application/json'       -d "{\"session_id\":\"${CORDON_AUTOSAVE_SESSION:-default}\"}" "http://127.0.0.1:${BACKEND_PORT}/v1/session/save"       && echo "launcher: saved live state to ${AUTOSAVE}.{cinf,cnod}" >&2 || echo "launcher: autosave failed" >&2
  fi
  [ -n "$gateway_pid" ] && kill -TERM "$gateway_pid" 2>/dev/null || true
  [ -n "$backend_pid" ] && kill -TERM "$backend_pid" 2>/dev/null || true
  wait 2>/dev/null || true
}
on_signal() { echo "launcher: signal received, shutting down" >&2; shutdown; exit 0; }
trap on_signal TERM INT

LD_PRELOAD="$SHIM" "$BIN" serve --port "$BACKEND_PORT" &
backend_pid=$!

AUTOSAVE="$CORDON_STATE_DIR/sessions/cordon_one_sess_${CORDON_AUTOSAVE_SESSION:-default}"

# Restore the state saved at the last clean shutdown, if enabled and present.
if [ "${CORDON_AUTOLOAD:-1}" = 1 ] && [ -f "${AUTOSAVE}.cinf" ] && [ -f "${AUTOSAVE}.cnod" ]; then
  RESTORE_ON_BOOT=1
else
  RESTORE_ON_BOOT=0
fi

# Wait for the backend to load all three checkpoints and listen.
for _ in $(seq 1 120); do
  if ! kill -0 "$backend_pid" 2>/dev/null; then echo "launcher: backend exited during startup" >&2; exit 1; fi
  if curl -fsS -o /dev/null "http://127.0.0.1:${BACKEND_PORT}/health" 2>/dev/null; then break; fi
  sleep 0.5
done
if [ "$RESTORE_ON_BOOT" = 1 ]; then
  curl -fsS -m 60 -X POST -H 'Content-Type: application/json'     -d "{\"session_id\":\"${CORDON_AUTOSAVE_SESSION:-default}\"}" "http://127.0.0.1:${BACKEND_PORT}/v1/session/load"     && echo " <- launcher: restored state from ${AUTOSAVE}.{cinf,cnod}" >&2 || echo "launcher: restore on boot failed" >&2
fi

export CORDON_BACKEND_PID="$backend_pid"
"$GATEWAY" --listen "$PORT" --backend "$BACKEND_PORT" --max-body "$MAX_BODY" &
gateway_pid=$!

# Supervise: exit (triggering systemd restart) if either child dies.
while :; do
  if ! kill -0 "$backend_pid" 2>/dev/null; then echo "launcher: backend died" >&2; shutdown; exit 1; fi
  if ! kill -0 "$gateway_pid" 2>/dev/null; then echo "launcher: gateway died" >&2; shutdown; exit 1; fi
  sleep 1 &
  wait $! || true
done
