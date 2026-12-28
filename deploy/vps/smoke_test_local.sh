#!/usr/bin/env bash
# smoke_test_local.sh — end-to-end loopback verification of the Cordon One RC1
# VPS kit. Runs without root, never touches a remote host, and never writes to
# the frozen checkpoints.
#
#   CHECKPOINT_SRC   directory with the frozen RC1 checkpoints
#                    [first of <repo>/runs, /workspace/cordon-inf/runs]
#   MANIFEST         SHA-256 manifest [ /workspace/cordon-inf/runs/SHA256SUMS_ONE.txt
#                    if present, else <repo>/runs/SHA256SUMS_ONE.txt ]
set -uo pipefail
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(cd "$HERE/../.." && pwd)"
export OMP_NUM_THREADS=1
FROZEN=/workspace/cordon-inf/runs

CKPT="${CHECKPOINT_SRC:-}"
if [ -z "$CKPT" ]; then
  for c in "$REPO/runs" "$FROZEN"; do [ -f "$c/cordon_one_core.cinf" ] && { CKPT="$c"; break; }; done
fi
MANIFEST="${MANIFEST:-}"
if [ -z "$MANIFEST" ]; then
  if [ -f "$FROZEN/SHA256SUMS_ONE.txt" ]; then MANIFEST="$FROZEN/SHA256SUMS_ONE.txt"; else MANIFEST="$REPO/runs/SHA256SUMS_ONE.txt"; fi
fi

WORK="$(mktemp -d "${TMPDIR:-/tmp}/cordon-vps-smoke.XXXXXX")"
RESULTS="$WORK/results.txt"
: > "$RESULTS"
FAILS=0
pass() { echo "PASS $*" | tee -a "$RESULTS"; }
fail() { echo "FAIL $*" | tee -a "$RESULTS"; FAILS=$((FAILS + 1)); }
LAUNCH_PID=""
cleanup() {
  if [ -n "$LAUNCH_PID" ] && kill -0 "$LAUNCH_PID" 2>/dev/null; then
    kill -TERM "$LAUNCH_PID" 2>/dev/null; wait "$LAUNCH_PID" 2>/dev/null
  fi
}
trap cleanup EXIT

frozen_before="$(cd "$FROZEN" 2>/dev/null && sha256sum cordon_one_*.cinf 2>/dev/null; stat -c '%n %a %Y' cordon_one_*.cinf 2>/dev/null)"

echo "== Cordon One RC1 VPS kit: local loopback smoke test =="
echo "repo=$REPO checkpoints=$CKPT manifest=$MANIFEST work=$WORK"

# 1. Frozen checkpoint integrity (read-only).
# The manifest lists repo-relative paths (runs/cordon_one_*.cinf), so check it
# from the directory that contains runs/ (the frozen runs dir or its parent).
MDIR="$(dirname "$MANIFEST")"; MBASE="$MDIR"
[ "$(basename "$MDIR")" = runs ] && MBASE="$(dirname "$MDIR")"
MREL="${MANIFEST#"$MBASE"/}"
( cd "$MBASE" && sha256sum -c --strict "$MREL" ) && pass "sha256sum -c $MREL (from $MBASE)" || fail "sha256sum -c $MREL (from $MBASE)"
for f in cordon_one_core.cinf cordon_one_binder.cinf cordon_one_exec.cinf; do
  want="$(awk -v f="runs/$f" '$2 == f {print $1}' "$MANIFEST")"
  got="$(sha256sum "$CKPT/$f" | awk '{print $1}')"
  [ -n "$want" ] && [ "$want" = "$got" ] && pass "$f sha256=$got" || fail "$f digest mismatch (manifest=$want actual=$got)"
done

# 2. Build (compiler fixpoint + cordon-one + gateway + shim).
cd "$REPO"
if [ ! -x build/cordon ] || [ ! -x build/cordon-one ]; then
  sh bootstrap/build.sh > "$WORK/build.log" 2>&1 || { cat "$WORK/build.log"; fail "compiler build"; }
  ./build/cordon build inf/inf_core.cor inf/inf_memory.cor inf/inf_ckpt.cor inf/inf_data.cor inf/inf_exec.cor inf/inf_collab.cor \
    one/one_nodus.cor one/one_data.cor one/one_train.cor one/one_pointer.cor one/one_engine.cor one/one_server.cor \
    one/one_eval.cor one/one_cli.cor -o build/cordon-one >> "$WORK/build.log" 2>&1 || fail "cordon-one build"
fi
if cmp -s build/cordon-stage2.cpp build/cordon-stage3.cpp; then pass "compiler fixpoint stage2 == stage3 (byte-identical)"; else fail "compiler fixpoint"; fi
gcc -O2 -Wall -o "$WORK/cordon-one-gateway" deploy/vps/cordon_one_gateway.c || fail "gateway build"
gcc -shared -fPIC -O2 -Wall -o "$WORK/cordon_one_redirect.so" deploy/vps/cordon_one_redirect.c -ldl || fail "shim build"
pass "built gateway + redirect shim"

# 3. Stage an install root exactly like /opt/cordon-one (copies of checkpoints).
ROOT="$WORK/opt/cordon-one"
STATE="$WORK/var/lib/cordon-one"
mkdir -p "$ROOT/bin" "$ROOT/lib" "$ROOT/build" "$ROOT/runs" "$STATE/sessions"
cp build/cordon-one "$ROOT/bin/cordon-one"
cp build/cordon "$ROOT/build/cordon"
cp "$WORK/cordon-one-gateway" "$ROOT/bin/cordon-one-gateway"
cp "$WORK/cordon_one_redirect.so" "$ROOT/lib/cordon_one_redirect.so"
cp "$MANIFEST" "$ROOT/runs/SHA256SUMS_ONE.txt"
for f in cordon_one_core.cinf cordon_one_binder.cinf cordon_one_exec.cinf; do cp "$CKPT/$f" "$ROOT/runs/$f"; chmod 0444 "$ROOT/runs/$f"; done
bash deploy/vps/verify_checkpoints.sh "$ROOT" > "$WORK/verify.log" 2>&1 && pass "verify_checkpoints.sh on staged install root" || { cat "$WORK/verify.log"; fail "verify_checkpoints.sh"; }

free_port() { python3 -c 'import socket
s=socket.socket(); s.bind(("127.0.0.1",0)); print(s.getsockname()[1]); s.close()'; }
PORT="$(free_port)"; BPORT="$(free_port)"
BASE="http://127.0.0.1:$PORT"

start_stack() {
  CORDON_ROOT="$ROOT" CORDON_STATE_DIR="$STATE" CORDON_PORT="$PORT" CORDON_BACKEND_PORT="$BPORT" \
    bash deploy/vps/cordon-one-launch.sh >> "$WORK/launch.log" 2>&1 &
  LAUNCH_PID=$!
  for _ in $(seq 1 120); do
    curl -fsS -o /dev/null "$BASE/health" 2>/dev/null && return 0
    kill -0 "$LAUNCH_PID" 2>/dev/null || return 1
    sleep 0.5
  done
  return 1
}
stop_stack() {
  [ -n "$LAUNCH_PID" ] || return 0
  kill -TERM "$LAUNCH_PID" 2>/dev/null; wait "$LAUNCH_PID" 2>/dev/null
  LAUNCH_PID=""
  for _ in $(seq 1 40); do
    ss -ltnH "sport = :$PORT or sport = :$BPORT" | grep -q . || return 0
    sleep 0.25
  done
  return 1
}

start_stack && pass "booted RC1 backend + gateway on loopback ports $PORT/$BPORT" || { cat "$WORK/launch.log"; fail "boot"; }

# 4. Loopback-only binding.
listeners="$(ss -ltnH | awk '{print $4}' | grep -E ":($PORT|$BPORT)\$" | sort | tr '\n' ' ')"
if [ -n "$listeners" ] && ! echo "$listeners" | grep -vqE "^127\.0\.0\.1:($PORT|$BPORT)( 127\.0\.0\.1:($PORT|$BPORT) )?\$"; then
  pass "listeners are loopback-only: $listeners"
else
  fail "listener exposure check: '$listeners'"
fi

code() { curl -sS -m 120 -o "$WORK/body" -w '%{http_code}' "$@"; }
chat() { code -X POST -H 'Content-Type: application/json' -d "{\"session_id\":\"smoke\",\"message\":\"$1\"}" "$BASE$2"; }

# 5. Health + aliases.
c="$(code "$BASE/health")"; b="$(cat "$WORK/body")"
[ "$c" = 200 ] && { [[ "$b" == *'"version":"cordon-one-rc1"'* ]] || [[ "$b" == *'"version":"cordon-one-rc2"'* ]]; } && pass "GET /health -> HTTP $c $b" || fail "GET /health -> HTTP $c $b"
c="$(code "$BASE/status")"; b="$(cat "$WORK/body")"
[ "$c" = 200 ] && [[ "$b" == *'cordon-one-gateway'* ]] && pass "GET /status -> HTTP $c $b" || fail "GET /status -> HTTP $c $b"

# 6. Multi-turn chat through POST /chat (alias) and /v1/chat.
declare -a LAT
step() { # label message path expect-substring
  local t0 t1 c b ms
  t0="$(date +%s%N)"
  c="$(chat "$2" "$3")"; b="$(cat "$WORK/body")"
  t1="$(date +%s%N)"; ms=$(( (t1 - t0) / 1000000 ))
  LAT+=("$ms")
  if [ "$c" = 200 ] && [[ "$b" == *"$4"* ]]; then pass "$1 POST $3 -> HTTP $c (${ms} ms) $b"; else fail "$1 POST $3 -> HTTP $c $b"; fi
}
step "turn1 greeting" "Hello" /chat '"reply":'
step "turn2 nodus store" "Remember that my server port = 8080." /chat 'Stored in Nodus memory'
step "turn3 nodus recall" "What is my server port?" /v1/chat '8080'
step "turn4 nodus update" "Actually, my server port is now 9090." /chat '9090'
step "turn5 recall updated" "What is my server port?" /chat '9090'
step "turn6 sandboxed .cor arithmetic" "What is 63 + 29?" /chat '92'
if [[ "$(cat "$WORK/body")" == *'one_exec_aki'* ]]; then pass "arithmetic routed through sandboxed .cor execution (one_exec_aki)"; else fail "arithmetic route: $(cat "$WORK/body")"; fi

c="$(code "$BASE/memory")"; b="$(cat "$WORK/body")"
[ "$c" = 200 ] && [[ "$b" == *'9090'* ]] && pass "GET /memory -> HTTP $c $b" || fail "GET /memory -> HTTP $c $b"

# 7. Save session -> durable state dir.
c="$(code -X POST -H 'Content-Type: application/json' -d '{"session_id":"smoke"}' "$BASE/v1/session/save")"; b="$(cat "$WORK/body")"
[ "$c" = 200 ] && [[ "$b" == *'"saved":true'* ]] && pass "POST /v1/session/save -> HTTP $c $b" || fail "save -> HTTP $c $b"
if [ -f "$STATE/sessions/cordon_one_sess_smoke.cnod" ] && [ -f "$STATE/sessions/cordon_one_sess_smoke.cinf" ] && head -c 5 "$STATE/sessions/cordon_one_sess_smoke.cnod" | grep -q CNOD1 && head -c 4 "$STATE/sessions/cordon_one_sess_smoke.cinf" | grep -q CINF; then
  pass "session persisted in state dir (CNOD + CINF): $(ls "$STATE/sessions" | tr '\n' ' ')"
else
  fail "session files not in $STATE/sessions"
fi
ls /tmp/cordon_one_sess_smoke.* >/dev/null 2>&1 && fail "session leaked into /tmp" || pass "no session files written to /tmp"

# traversal attempt must not escape the state dir
code -X POST -H 'Content-Type: application/json' -d '{"session_id":"../../smoke_escape"}' "$BASE/v1/session/save" >/dev/null
[ -e "$WORK/var/lib/smoke_escape.cnod" ] || [ -e /smoke_escape.cnod ] && fail "session id traversal escaped" || pass "session id path traversal refused"

# request size cap
big="$(python3 -c 'print("x"*70000)')"
c="$(code -X POST -H 'Content-Type: application/json' -d "{\"message\":\"$big\"}" "$BASE/v1/chat")"
[ "$c" = 413 ] && pass "oversized request -> HTTP $c" || fail "oversized request -> HTTP $c"
c="$(code "$BASE/does-not-exist")"
[ "$c" = 404 ] && pass "unknown path -> HTTP $c" || fail "unknown path -> HTTP $c"

# 8. Latency sample (health + memory recall) and peak RAM.
for _ in $(seq 1 20); do
  t0="$(date +%s%N)"; curl -sS -o /dev/null "$BASE/health"; t1="$(date +%s%N)"; echo $(( (t1 - t0) / 1000 )) >> "$WORK/lat_health_us"
done
for _ in $(seq 1 10); do
  t0="$(date +%s%N)"; chat "What is my server port?" /chat >/dev/null; t1="$(date +%s%N)"; echo $(( (t1 - t0) / 1000 )) >> "$WORK/lat_recall_us"
done
pct() { sort -n "$1" | awk -v p="$2" '{a[NR]=$1} END {i=int((p/100)*NR+0.999); if (i<1) i=1; printf "%.2f", a[i]/1000}'; }
echo "LATENCY /health  n=20 p50=$(pct "$WORK/lat_health_us" 50) ms p95=$(pct "$WORK/lat_health_us" 95) ms" | tee -a "$RESULTS"
echo "LATENCY /chat recall n=10 p50=$(pct "$WORK/lat_recall_us" 50) ms p95=$(pct "$WORK/lat_recall_us" 95) ms" | tee -a "$RESULTS"

backend_pid="$(curl -sS "$BASE/status" | sed -n 's/.*"backend_pid":\([0-9]*\).*/\1/p')"
gw_pid="$(pgrep -f "$ROOT/bin/cordon-one-gateway" | head -n 1)"
bhwm="$(awk '/VmHWM/ {printf "%.2f", $2/1024}' /proc/"$backend_pid"/status 2>/dev/null)"
brss="$(awk '/VmRSS/ {printf "%.2f", $2/1024}' /proc/"$backend_pid"/status 2>/dev/null)"
ghwm="$(awk '/VmHWM/ {printf "%.2f", $2/1024}' /proc/"$gw_pid"/status 2>/dev/null)"
echo "RAM backend VmHWM=${bhwm} MB VmRSS=${brss} MB; gateway VmHWM=${ghwm} MB" | tee -a "$RESULTS"
awk -v m="${bhwm:-99999}" 'BEGIN {exit !(m < 1024)}' && pass "peak backend RAM under 1 GB" || fail "peak backend RAM ${bhwm} MB"

# 9. Backup + restore of session/Nodus state.
BK="$WORK/backups"
SERVICE= STATE_DIR="$STATE" bash deploy/vps/backup_state.sh "$BK" > "$WORK/backup.log" 2>&1 && pass "backup_state.sh: $(tail -n 1 "$WORK/backup.log")" || { cat "$WORK/backup.log"; fail "backup_state.sh"; }
SNAP="$(ls -1t "$BK"/cordon-one-state-*.tar.gz | head -n 1)"
tar -tzf "$SNAP" | grep -q 'cordon_one_sess_smoke.cnod' && pass "snapshot contains CNOD Nodus memory + manifest" || fail "snapshot missing CNOD"

# Mutate live memory after the backup, persist it.
chat "Actually, my server port is now 7070." /chat >/dev/null
code -X POST -H 'Content-Type: application/json' -d '{"session_id":"smoke"}' "$BASE/v1/session/save" >/dev/null
grep -q 7070 "$STATE/sessions/cordon_one_sess_smoke.cnod" && pass "post-backup mutation persisted (7070)" || fail "mutation not persisted"

stop_stack && pass "clean shutdown before restore (ports released)" || fail "shutdown before restore"
SERVICE= STATE_DIR="$STATE" bash deploy/vps/restore_state.sh "$SNAP" > "$WORK/restore.log" 2>&1 && pass "restore_state.sh: $(grep restored "$WORK/restore.log")" || { cat "$WORK/restore.log"; fail "restore_state.sh"; }
if grep -q 9090 "$STATE/sessions/cordon_one_sess_smoke.cnod" && ! grep -q 7070 "$STATE/sessions/cordon_one_sess_smoke.cnod"; then
  pass "restored CNOD holds pre-mutation value 9090"
else
  fail "restored CNOD content: $(cat "$STATE/sessions/cordon_one_sess_smoke.cnod")"
fi
# Tamper detection
cp "$SNAP" "$WORK/tampered.tar.gz"; cp "$SNAP.sha256" "$WORK/tampered.tar.gz.sha256"; printf 'x' >> "$WORK/tampered.tar.gz"
SERVICE= STATE_DIR="$STATE" bash deploy/vps/restore_state.sh "$WORK/tampered.tar.gz" > "$WORK/tamper.log" 2>&1 && fail "tampered snapshot accepted" || pass "tampered snapshot rejected by restore_state.sh"

start_stack && pass "rebooted stack after restore" || fail "reboot after restore"
c="$(code -X POST -H 'Content-Type: application/json' -d '{"session_id":"smoke"}' "$BASE/v1/session/load")"; b="$(cat "$WORK/body")"
[ "$c" = 200 ] && [[ "$b" == *'"loaded":true'* ]] && pass "POST /v1/session/load (restored) -> HTTP $c $b" || fail "load -> HTTP $c $b"
c="$(chat "What is my server port?" /chat)"; b="$(cat "$WORK/body")"
[ "$c" = 200 ] && [[ "$b" == *'9090'* ]] && [[ "$b" != *'7070'* ]] && pass "recall after restore -> HTTP $c $b" || fail "recall after restore -> HTTP $c $b"

# 10. Clean shutdown.
stop_stack && pass "clean shutdown (launcher, backend and gateway stopped; ports released)" || fail "clean shutdown"
grep -q CORDON_ONE_SERVER_STOPPED "$WORK/launch.log" && pass "backend logged CORDON_ONE_SERVER_STOPPED" || echo "note: backend stop log: $(grep -c STOPPED "$WORK/launch.log")"

# 11. Frozen checkpoints untouched.
frozen_after="$(cd "$FROZEN" 2>/dev/null && sha256sum cordon_one_*.cinf 2>/dev/null; stat -c '%n %a %Y' cordon_one_*.cinf 2>/dev/null)"
[ "$frozen_before" = "$frozen_after" ] && pass "frozen checkpoints in $FROZEN unchanged (sha256, mode, mtime)" || fail "frozen checkpoints changed"

echo "== summary =="
cat "$RESULTS"
if [ "$FAILS" = 0 ]; then echo "SMOKE TEST PASS"; else echo "SMOKE TEST FAIL ($FAILS failures)"; fi
echo "logs: $WORK"
exit "$FAILS"
