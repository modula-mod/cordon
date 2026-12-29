#!/bin/sh
# money_anchor tool tests: prepare/verify/hashfile against fixture
# records and a hand-built FORMAT-fixture bundle (fabricated
# asset.json / proof-verify.txt in the cordon-anchor-bundle v1 sibling
# format — NOT a real chain proof; no chain submission is made).
#
# Requires the toolchain built first:  sh bootstrap/build.sh
# Run from the repo root:              sh tests/money_anchor_test.sh
set -eu
cd "$(dirname "$0")/.."
PASS=0
ok() { PASS=$((PASS + 1)); echo "ok $PASS - $1"; }
fail() { echo "FAIL - $1"; exit 1; }

CORDON=./build/cordon
[ -x "$CORDON" ] || fail "build/cordon missing - run sh bootstrap/build.sh first"
"$CORDON" build tools/money_anchor.cor -o build/money_anchor > /dev/null || fail "money_anchor build"
TOOL=./build/money_anchor
ok "build tools/money_anchor.cor"

TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT

# --- fixture records (canonical bytes, design example shape) ---
GENESIS_SHA=$(printf 'GENESIS placeholder sender' | sha256sum | cut -d' ' -f1)
CREATOR_SHA=$(printf 'GENESIS placeholder creator' | sha256sum | cut -d' ' -f1)
printf '%s' "{\"v\":1,\"scheme\":\"modula-money-anchor/v1\",\"eventType\":\"money.scheme-activated\",\"aggregateType\":\"moneyScheme\",\"aggregateId\":\"scheme-1\",\"provider\":\"stripe\",\"providerReference\":\"scheme-activation-1\",\"amountMinor\":0,\"currency\":\"GBP\",\"senderCommit\":\"$GENESIS_SHA\",\"creatorCommit\":\"$CREATOR_SHA\",\"occurredAt\":\"2026-12-29T13:00:00Z\",\"prevHash\":\"GENESIS\"}" > "$TMP/rec1.json"
REC1_SHA=$(sha256sum "$TMP/rec1.json" | cut -d' ' -f1)
printf '%s' "{\"v\":1,\"scheme\":\"modula-money-anchor/v1\",\"eventType\":\"creator.tip-settled\",\"aggregateType\":\"creatorTip\",\"aggregateId\":\"tip-1\",\"provider\":\"stripe\",\"providerReference\":\"pi_fixture_1\",\"amountMinor\":500,\"currency\":\"GBP\",\"senderCommit\":\"$GENESIS_SHA\",\"creatorCommit\":\"$CREATOR_SHA\",\"occurredAt\":\"2026-12-29T13:05:00Z\",\"prevHash\":\"$REC1_SHA\"}" > "$TMP/rec2.json"
REC2_SHA=$(sha256sum "$TMP/rec2.json" | cut -d' ' -f1)

# --- hashfile ---
OUT=$("$TOOL" hashfile "$TMP/rec2.json")
[ "$OUT" = "sha256 $REC2_SHA" ] || fail "hashfile: $OUT"
ok "hashfile matches sha256sum"

# --- prepare ---
OUT=$("$TOOL" prepare "$TMP/rec2.json" money-tip-1)
echo "$OUT" | grep -qx "anchor_digest $REC2_SHA" || fail "prepare digest line: $OUT"
echo "$OUT" | grep -qx "anchor_record cordon-anchor-v1 kind=money label=money-tip-1 event_sha256=$REC2_SHA" || fail "prepare record line: $OUT"
ok "prepare emits digest + anchor record"

# --- hand-built fixture bundle (FORMAT fixture, not a chain proof) ---
B="$TMP/bundle"
{
  echo "cordon-anchor-bundle v1"
  echo "record cordon-anchor-v1 kind=money label=money-tip-1 event_sha256=$REC2_SHA"
  echo "chain_id dimon-devnet-anchor-1"
  echo "height 42"
  echo "asset_id asset-fixture-1"
  echo "app_hash 0000000000000000000000000000000000000000000000000000000000000000"
} > "$B"
printf '%s\n' "{\"height\":42,\"asset_id\":\"asset-fixture-1\"}" > "$B.receipt.json"
printf '%s\n' "{\"asset_id\":\"asset-fixture-1\",\"metadata_sha256\":\"$REC2_SHA\",\"edition\":\"cordon-anchor:money-tip-1\",\"cap\":1}" > "$B.asset.json"
printf '%s\n' "{\"format\":\"dimon-merkle-proof-v1\",\"key\":\"asset/asset-fixture-1\"}" > "$B.proof.json"
printf '%s\n' "{\"format\":\"dimon-merkle-proof-v1\",\"chain_id\":\"dimon-devnet-anchor-1\",\"height\":42,\"key\":\"asset/asset-fixture-1\",\"present\":true,\"app_hash\":\"0000000000000000000000000000000000000000000000000000000000000000\"}" > "$B.proof-verify.txt"

# --- verify: MATCH (with and without prev) ---
OUT=$("$TOOL" verify "$TMP/rec2.json" "$B" "$TMP/rec1.json")
[ "$OUT" = "MATCH event_sha256 $REC2_SHA" ] || fail "verify with prev: $OUT"
ok "verify MATCH with correct prev record"
OUT=$("$TOOL" verify "$TMP/rec2.json" "$B")
[ "$OUT" = "MATCH event_sha256 $REC2_SHA" ] || fail "verify without prev: $OUT"
ok "verify MATCH without prev record"

# --- verify: tampered record -> MISMATCH ---
printf '%s' "$(cat "$TMP/rec2.json")" | sed 's/500/501/' > "$TMP/rec2-tampered.json"
if "$TOOL" verify "$TMP/rec2-tampered.json" "$B" "$TMP/rec1.json" > "$TMP/out.txt" 2>&1; then
  fail "verify of tampered record exited 0"
fi
grep -q '^MISMATCH' "$TMP/out.txt" || fail "verify of tampered record did not print MISMATCH: $(cat "$TMP/out.txt")"
ok "verify tampered record -> MISMATCH"

# --- verify: wrong prev -> MISMATCH ---
if "$TOOL" verify "$TMP/rec2.json" "$B" "$TMP/rec2.json" > "$TMP/out.txt" 2>&1; then
  fail "verify with wrong prev exited 0"
fi
grep -q '^MISMATCH prevHash' "$TMP/out.txt" || fail "verify with wrong prev did not print MISMATCH prevHash: $(cat "$TMP/out.txt")"
ok "verify wrong prev -> MISMATCH prevHash"

# --- prepare: missing scheme -> refusal (exit 1, stderr) ---
printf '%s' '{"v":1,"eventType":"creator.tip-settled"}' > "$TMP/noscheme.json"
if "$TOOL" prepare "$TMP/noscheme.json" x > /dev/null 2> "$TMP/err.txt"; then
  fail "prepare of scheme-less record exited 0"
fi
grep -q 'modula-money-anchor/v1' "$TMP/err.txt" || fail "prepare refusal stderr unclear: $(cat "$TMP/err.txt")"
ok "prepare missing scheme -> refusal"

# --- prepare: missing file -> refusal ---
if "$TOOL" prepare "$TMP/does-not-exist.json" x > /dev/null 2>&1; then
  fail "prepare of missing file exited 0"
fi
ok "prepare missing file -> refusal"

# --- usage -> exit 2 ---
rc=0
"$TOOL" > /dev/null 2>&1 || rc=$?
[ "$rc" -eq 2 ] || fail "bare invocation exited $rc, expected 2"
ok "usage error exits 2"

echo "money_anchor: all $PASS checks passed"
