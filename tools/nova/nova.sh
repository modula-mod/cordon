#!/bin/sh
# Cordon Nova driver - injects the governed generation timestamp (UTC)
# as the final argument of generate/batch, keeping the tool itself a
# pure function of its recorded inputs.
#   nova.sh govern   PARENTDIR REGISTRY
#   nova.sh verify   CHILDDIR REGISTRY
#   nova.sh generate PARENTDIR REGISTRY MOLIBOO_ID CHARACTER_FILE NONCE AMP OUTDIR
#   nova.sh batch    PARENTDIR REGISTRY MOLIBOO_ID CHARACTER_FILE COUNT AMP OUTROOT
# NOVA_BIN overrides the tool path (default build/nova-gen).
set -e
BIN="${NOVA_BIN:-build/nova-gen}"
cmd="$1"; shift
case "$cmd" in
  generate|batch) exec "$BIN" "$cmd" "$@" "$(date -u +%Y-%m-%dT%H:%M:%SZ)" ;;
  govern|verify) exec "$BIN" "$cmd" "$@" ;;
  *) echo "usage: nova.sh <govern|generate|verify|batch> ..." >&2; exit 2 ;;
esac
