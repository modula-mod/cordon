#!/bin/sh
# dimon-anchor.sh — orchestration glue for the Cordon -> DIMON linkage.
#
# This script is INFRASTRUCTURE, not Cordon code: shell orchestration is the
# recorded ADR-004 migration blocker, named here rather than hidden. The
# Cordon-side work (hash recomputation, verification, refusal to anchor an
# unverified artifact) lives in tools/dimon_anchor.cor; the chain-side work
# uses DIMON's own interfaces (dimond CLI + dimon-proof-verify). This script
# only sequences them and saves the evidence bundle.
#
# Anchors ONE verified V1 checkpoint manifest hash per invocation:
#   1. dimon_anchor prepare  — recompute + verify checkpoint, emit digest
#   2. dimond tx asset-create --metadata-sha256 <digest>
#      (devnet only; fee 10000 dim burned from the devnet anchor account;
#       the digest lands on an immutable Asset record — see DIMON-ANCHOR.md
#       for why asset_create is the vehicle and what its limits are)
#   3. dimond query asset <id>          — read the digest back from state
#   4. dimond query proof asset/<id>    — sparse-Merkle inclusion proof
#   5. dimon-proof-verify               — verify proof against the AppHash
#   6. write the anchor bundle (receipt + query + proof + verify output)
#
# Required env:
#   ANCHOR_TOOL   path to the built dimon_anchor binary
#   DIMOND        path to dimond (built from dimon main 15d4bdc6)
#   DIMON_NODE    RPC URL, e.g. http://127.0.0.1:26661
#   DIMON_CHAIN_ID  e.g. dimon-devnet-anchor-1
#   DIMON_KEY     path to the DEVNET anchor account key file (0600, server-side)
#   PROOF_VERIFY  path to dimon-proof-verify
# Args: <ckpt-dir> <label> <bundle-out-path>
#
# STATUS: first executed 2026-12-29 (Andrei's go-ahead, main chat 13:24 GMT).
# Runtime details confirmed on that run: the broadcast receipt is a flat
# document with top-level `asset_id`, `height`, `tx_id`, `cometbft_tx_hash`
# (so `.asset_id` / `.height` below are correct); the AppHash source is the
# block H+1 header exactly as docs/PROOF-VERIFY.md says — but block H+1
# must be waited for (see the wait loop at the app_hash extraction).
set -eu

CKPT="$1"; LABEL="$2"; BUNDLE="$3"

prep=$("$ANCHOR_TOOL" prepare "$CKPT" "$LABEL")
digest=$(printf '%s\n' "$prep" | awk '/^anchor_digest/{print $2}')
record=$(printf '%s\n' "$prep" | awk '/^anchor_record/{print substr($0, index($0,$2))}')
[ -n "$digest" ] || { echo "no digest from prepare" >&2; exit 1; }

receipt=$("$DIMOND" tx asset-create \
  --key "$DIMON_KEY" --chain-id "$DIMON_CHAIN_ID" --node "$DIMON_NODE" \
  --edition "cordon-anchor:$LABEL" --cap 1 --metadata-sha256 "$digest")
printf '%s\n' "$receipt" > "$BUNDLE.receipt.json"

# Asset id + height come from the receipt's result document (confirm field
# names on first run; the CLI prints height, tx_id and cometbft_tx_hash).
height=$(printf '%s' "$receipt" | jq -r '.height')
asset_id=$(printf '%s' "$receipt" | jq -r '.result.asset_id // .asset_id')

asset_json=$("$DIMOND" query asset "$asset_id" --node "$DIMON_NODE")
printf '%s\n' "$asset_json" > "$BUNDLE.asset.json"

proof_json=$("$DIMOND" query proof "asset/$asset_id" --node "$DIMON_NODE")
printf '%s\n' "$proof_json" > "$BUNDLE.proof.json"

# AppHash at the height AFTER the anchor height, from the block header.
# Block H+1 may not exist yet when we get here (the anchor tx just landed
# in block H); wait for it — first execution (2026-12-29) failed exactly
# here, reading an empty app_hash from a not-yet-produced block.
app_hash=""
for _try in 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20 21 22 23 24 25 26 27 28 29 30; do
  app_hash=$(curl -s "$DIMON_NODE/block?height=$((height + 1))" | jq -r '.result.block.header.app_hash // empty')
  [ -n "$app_hash" ] && break
  sleep 2
done
[ -n "$app_hash" ] || { echo "no app_hash from block $((height + 1)) after 60s" >&2; exit 1; }
"$PROOF_VERIFY" --proof "$BUNDLE.proof.json" --chain-id "$DIMON_CHAIN_ID" \
  --height "$height" --app-hash "$app_hash" --key "asset/$asset_id" \
  > "$BUNDLE.proof-verify.txt"

# Independent artifact-side re-check: the checkpoint still hashes to the
# anchored digest.
"$ANCHOR_TOOL" verify "$CKPT" "$digest" > "$BUNDLE.artifact-verify.txt"

{
  echo "cordon-anchor-bundle v1"
  echo "record $record"
  echo "chain_id $DIMON_CHAIN_ID"
  echo "height $height"
  echo "asset_id $asset_id"
  echo "app_hash $app_hash"
} > "$BUNDLE"

echo "anchored $digest at height $height as asset $asset_id; bundle in $BUNDLE*"
