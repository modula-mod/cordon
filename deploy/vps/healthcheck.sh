#!/usr/bin/env bash
# healthcheck.sh [BASE_URL] — post-deploy health check of the Cordon One API.
# Checks GET /health, POST /chat, GET /memory and GET /status.
#   CORDON_API_TOKEN  sent as a bearer token when set.
set -euo pipefail
BASE="${1:-http://127.0.0.1:8080}"
auth=()
[ -n "${CORDON_API_TOKEN:-}" ] && auth=(-H "Authorization: Bearer $CORDON_API_TOKEN")
fail=0
check() { # name method path [data] expected-substring
  local name="$1" method="$2" path="$3" data="$4" want="$5" out code body
  if [ "$method" = POST ]; then
    out="$(curl -sS -m 120 -o /tmp/.cordon_hc_body.$$ -w '%{http_code}' -X POST -H 'Content-Type: application/json' "${auth[@]}" -d "$data" "$BASE$path" || true)"
  else
    out="$(curl -sS -m 30 -o /tmp/.cordon_hc_body.$$ -w '%{http_code}' "${auth[@]}" "$BASE$path" || true)"
  fi
  code="$out"; body="$(cat /tmp/.cordon_hc_body.$$ 2>/dev/null || true)"; rm -f /tmp/.cordon_hc_body.$$
  if [ "$code" = 200 ] && [[ "$body" == *"$want"* ]]; then
    echo "PASS $name $method $path -> HTTP $code"
  else
    echo "FAIL $name $method $path -> HTTP ${code:-none} body=${body:0:200}"; fail=1
  fi
}
check health GET  /health "" '"status":"ok"'
check chat   POST /chat   '{"session_id":"healthcheck","message":"Hello"}' '"reply":'
check memory GET  /memory "" '"records":'
check status GET  /status "" '"gateway":"cordon-one-gateway"'
[ "$fail" = 0 ] && echo "HEALTHCHECK PASS" || { echo "HEALTHCHECK FAIL"; exit 1; }
