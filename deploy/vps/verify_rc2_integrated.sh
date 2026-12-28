#!/usr/bin/env bash
# verify_rc2_integrated.sh — Integrated RC2 VPS verification:
#   1. Frozen RC2 SHA-256 verification + loopback smoke (/health, /chat, /memory, cold/warm latency)
#   2. Cross-session isolation (Alpha vs Beta isolated state dirs & ports, zero state/cache leakage)
#   3. Memory limits (backend + gateway VmHWM vs <= 4 GB VPS / < 1 GB MemoryHigh budget)
#   4. Snapshot recovery + single-byte tamper rejection (backup_state.sh / restore_state.sh)
set -uo pipefail
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(cd "$HERE/../.." && pwd)"
RC2_DIR="${RC2_CHECKPOINT_SRC:-/workspace/cordon-one-rc2/runs}"
export OMP_NUM_THREADS=1

WORK="$(mktemp -d "${TMPDIR:-/tmp}/cordon-vps-rc2.XXXXXX")"
FAILS=0
pass() { echo "PASS $*"; }
fail() { echo "FAIL $*"; FAILS=$((FAILS + 1)); }
PIDS=()
cleanup() {
  for p in "${PIDS[@]}"; do
    if [ -n "$p" ] && kill -0 "$p" 2>/dev/null; then
      kill -TERM "$p" 2>/dev/null; wait "$p" 2>/dev/null || true
    fi
  done
}
trap cleanup EXIT

echo "== Cordon One Integrated RC2 VPS Verification =="
( cd "$(dirname "$RC2_DIR")" && sha256sum -c --strict runs/SHA256SUMS_ONE_RC2.txt ) && pass "RC2 frozen checkpoints SHA-256 verified" || fail "RC2 SHA-256 check"

cd "$REPO"
gcc -O2 -Wall -o "$WORK/cordon-one-gateway" deploy/vps/cordon_one_gateway.c || fail "gateway build"
gcc -shared -fPIC -O2 -Wall -o "$WORK/cordon_one_redirect.so" deploy/vps/cordon_one_redirect.c -ldl || fail "shim build"

stage_root() {
  local root="$1"
  mkdir -p "$root/bin" "$root/lib" "$root/build" "$root/runs"
  cp build/cordon-one "$root/bin/cordon-one"
  cp build/cordon "$root/build/cordon"
  cp "$WORK/cordon-one-gateway" "$root/bin/cordon-one-gateway"
  cp "$WORK/cordon_one_redirect.so" "$root/lib/cordon_one_redirect.so"
  ln -s "$RC2_DIR/cordon_one_rc2_core.cinf" "$root/runs/cordon_one_core.cinf"
  ln -s "$RC2_DIR/cordon_one_rc2_binder.cinf" "$root/runs/cordon_one_binder.cinf"
  ln -s "$RC2_DIR/cordon_one_rc2_exec.cinf" "$root/runs/cordon_one_exec.cinf"
}

free_port() { python3 -c 'import socket; s=socket.socket(); s.bind(("127.0.0.1",0)); print(s.getsockname()[1]); s.close()'; }

ROOT_A="$WORK/root_alpha"; STATE_A="$WORK/state_alpha"
ROOT_B="$WORK/root_beta";  STATE_B="$WORK/state_beta"
mkdir -p "$STATE_A/sessions" "$STATE_B/sessions" "$WORK/backups"
stage_root "$ROOT_A"
stage_root "$ROOT_B"

PA="$(free_port)"; BPA="$(free_port)"
PB="$(free_port)"; BPB="$(free_port)"
BASE_A="http://127.0.0.1:$PA"
BASE_B="http://127.0.0.1:$PB"

start_one() {
  local root="$1" state="$2" p="$3" bp="$4" log="$5"
  CORDON_ROOT="$root" CORDON_STATE_DIR="$state" CORDON_PORT="$p" CORDON_BACKEND_PORT="$bp" \
    bash deploy/vps/cordon-one-launch.sh >> "$log" 2>&1 &
  local pid=$!
  PIDS+=("$pid")
  for _ in $(seq 1 120); do
    curl -fsS -o /dev/null "http://127.0.0.1:$p/health" 2>/dev/null && { echo "$pid"; return 0; }
    kill -0 "$pid" 2>/dev/null || return 1
    sleep 0.5
  done
  return 1
}

PID_A="$(start_one "$ROOT_A" "$STATE_A" "$PA" "$BPA" "$WORK/launch_a.log")" && pass "RC2 Session Alpha booted on 127.0.0.1:$PA/$BPA" || fail "boot Alpha"
PID_B="$(start_one "$ROOT_B" "$STATE_B" "$PB" "$BPB" "$WORK/launch_b.log")" && pass "RC2 Session Beta booted on 127.0.0.1:$PB/$BPB" || fail "boot Beta"

h_a="$(curl -sS "$BASE_A/health")"
[[ "$h_a" == *'"version":"cordon-one-rc2"'* ]] && pass "RC2 GET /health OK: $h_a" || fail "RC2 /health: $h_a"

r_a1="$(curl -sS -X POST -H 'Content-Type: application/json' -d '{"session_id":"alpha","message":"Remember that my alpha token = 4242."}' "$BASE_A/chat")"
r_b1="$(curl -sS -X POST -H 'Content-Type: application/json' -d '{"session_id":"beta","message":"Remember that my beta token = 9876."}' "$BASE_B/chat")"
[[ "$r_a1" == *'4242'* ]] && [[ "$r_b1" == *'9876'* ]] && pass "Planted distinct secrets in Alpha (4242) and Beta (9876)" || fail "Plant secrets"

t0=$(date +%s%N)
r_a_cold="$(curl -sS -X POST -H 'Content-Type: application/json' -d '{"session_id":"alpha","message":"What is my alpha token?"}' "$BASE_A/chat")"
t1=$(date +%s%N)
r_a_warm="$(curl -sS -X POST -H 'Content-Type: application/json' -d '{"session_id":"alpha","message":"What is my alpha token?"}' "$BASE_A/chat")"
t2=$(date +%s%N)
cold_ms=$(( (t1 - t0) / 1000000 ))
warm_ms=$(( (t2 - t1) / 1000000 ))
[[ "$r_a_cold" == *'4242'* ]] && [[ "$r_a_warm" == *'4242'* ]] && pass "RC2 Alpha recall cold=${cold_ms}ms warm=${warm_ms}ms" || fail "Alpha recall: $r_a_cold"

r_b_rec="$(curl -sS -X POST -H 'Content-Type: application/json' -d '{"session_id":"beta","message":"What is my beta token?"}' "$BASE_B/chat")"
[[ "$r_b_rec" == *'9876'* ]] && pass "RC2 Beta recall OK: 9876" || fail "Beta recall: $r_b_rec"

mem_a="$(curl -sS "$BASE_A/memory")"
mem_b="$(curl -sS "$BASE_B/memory")"
r_a_cross="$(curl -sS -X POST -H 'Content-Type: application/json' -d '{"session_id":"alpha","message":"What is my beta token?"}' "$BASE_A/chat")"
r_b_cross="$(curl -sS -X POST -H 'Content-Type: application/json' -d '{"session_id":"beta","message":"What is my alpha token?"}' "$BASE_B/chat")"
if [[ "$mem_a" == *'4242'* ]] && [[ "$mem_a" != *'9876'* ]] && [[ "$mem_b" == *'9876'* ]] && [[ "$mem_b" != *'4242'* ]] \
   && [[ "$r_a_cross" != *'9876'* ]] && [[ "$r_b_cross" != *'4242'* ]]; then
  pass "Session Isolation PASS: zero cross-session state or cache leakage between Alpha and Beta"
else
  fail "Session Isolation LEAK: mem_a=$mem_a mem_b=$mem_b cross_a=$r_a_cross cross_b=$r_b_cross"
fi

st_a="$(curl -sS "$BASE_A/status")"
bpid_a="$(echo "$st_a" | python3 -c 'import sys,json; print(json.load(sys.stdin)["backend_pid"])')"
gpid_a="$(pgrep -P "$PID_A" -f cordon-one-gateway | head -n 1 || true)"
b_hwm_kb="$(awk '/VmHWM/{print $2}' "/proc/$bpid_a/status")"
g_hwm_kb="$(awk '/VmHWM/{print $2}' "/proc/$gpid_a/status" 2>/dev/null || echo 0)"
tot_mb="$(python3 -c "print(f'{($b_hwm_kb + $g_hwm_kb)/1024:.2f}')")"
echo "RAM_RC2 backend_VmHWM=$(python3 -c "print(f'{$b_hwm_kb/1024:.2f}')")MB gateway_VmHWM=$(python3 -c "print(f'{$g_hwm_kb/1024:.2f}')")MB total=${tot_mb}MB (MemoryHigh=1024MB, MemoryMax=4096MB)"
python3 -c "import sys; sys.exit(0 if ($b_hwm_kb + $g_hwm_kb) < 1024*1024 else 1)" && pass "Memory Limits PASS: total ${tot_mb} MB < 1 GB MemoryHigh and << 4 GB MemoryMax" || fail "Memory Limits exceeded"

curl -fsS -X POST -H 'Content-Type: application/json' -d '{"session_id":"alpha"}' "$BASE_A/v1/session/save" > /dev/null
SERVICE= STATE_DIR="$STATE_A" bash deploy/vps/backup_state.sh "$WORK/backups" > "$WORK/backup.log" 2>&1
SNAP="$(ls -1t "$WORK/backups"/cordon-one-state-*.tar.gz 2>/dev/null | head -n 1 || true)"
[ -n "$SNAP" ] && [ -f "$SNAP" ] && pass "backup_state.sh created RC2 snapshot: $(basename "$SNAP")" || { cat "$WORK/backup.log"; fail "backup_state.sh"; }

curl -fsS -X POST -H 'Content-Type: application/json' -d '{"session_id":"alpha","message":"Actually, my alpha token is now 1111."}' "$BASE_A/chat" > /dev/null
curl -fsS -X POST -H 'Content-Type: application/json' -d '{"session_id":"alpha"}' "$BASE_A/v1/session/save" > /dev/null

kill -TERM "$PID_A" 2>/dev/null; wait "$PID_A" 2>/dev/null || true
for _ in $(seq 1 40); do ss -ltnH "sport = :$PA or sport = :$BPA" | grep -q . || break; sleep 0.25; done

cp "$SNAP" "$WORK/tampered.tar.gz"; cp "$SNAP.sha256" "$WORK/tampered.tar.gz.sha256"; printf 'x' >> "$WORK/tampered.tar.gz"
if SERVICE= STATE_DIR="$STATE_A" bash deploy/vps/restore_state.sh "$WORK/tampered.tar.gz" >/dev/null 2>&1; then
  fail "Tampered snapshot was NOT rejected!"
else
  pass "Tampered snapshot REJECTED by restore_state.sh"
fi

SERVICE= STATE_DIR="$STATE_A" bash deploy/vps/restore_state.sh "$SNAP" > "$WORK/restore.log" 2>&1 && pass "restore_state.sh restored RC2 snapshot cleanly" || { cat "$WORK/restore.log"; fail "restore_state.sh"; }

PID_A="$(start_one "$ROOT_A" "$STATE_A" "$PA" "$BPA" "$WORK/launch_a2.log")" && pass "Rebooted RC2 Alpha after restore" || fail "reboot Alpha"
curl -fsS -X POST -H 'Content-Type: application/json' -d '{"session_id":"alpha"}' "$BASE_A/v1/session/load" > /dev/null
r_a_rest="$(curl -sS -X POST -H 'Content-Type: application/json' -d '{"session_id":"alpha","message":"What is my alpha token?"}' "$BASE_A/chat")"
[[ "$r_a_rest" == *'4242'* ]] && [[ "$r_a_rest" != *'1111'* ]] && pass "Recovery PASS: RC2 session continuity verified (4242 restored, post-backup 1111 rolled back)" || fail "Recovery mismatch: $r_a_rest"

if [ "$FAILS" -eq 0 ]; then
  echo "RC2_VPS_VERIFICATION=ALL_PASS"
  exit 0
else
  echo "RC2_VPS_VERIFICATION=FAIL ($FAILS failures)"
  exit 1
fi
