#!/bin/sh
# reader.sh — the Cordon Code allowlisted reader (milestone pipeline).
#
# Reads exactly one file and prints a two-line header (path, sha256)
# followed by its content — or refuses. Refusal is by construction,
# checked BEFORE any open:
#
#   DENY (always, any root): credential and key material (*.env,
#   .env*, *credential*, *secret*, *.pem, *.key, id_rsa*, id_ed25519*),
#   the Seal issuer directory (*/.cordon-seal/*), preview-private
#   session stores (*/cordon-one/checkpoints/v1/private/*), and any
#   Nodus-private store path (*/nodus-private/*, */private/nodus/*).
#
#   ALLOW: regular files under the named roots only — the Cordon
#   clones and the Modula repositories on this machine.
#
# The script contains no network command of any kind: code content
# has no egress route through this tool.
#
# Usage: reader.sh <path>
# Exit: 0 read; 3 refused (reason on stderr); 4 not found / not a file.
set -u

path="$1"

refuse() { echo "REFUSED: $1" >&2; exit 3; }

base=$(basename "$path")
case "$base" in
    .env|.env.*|*.env|*credential*|*secret*|*.pem|*.key|id_rsa*|id_ed25519*)
        refuse "credential/key material class: $base" ;;
esac
case "$path" in
    */.cordon-seal/*)            refuse "Seal trust material" ;;
    */checkpoints/v1/private/*) refuse "preview-private session store" ;;
    */nodus-private/*)           refuse "Nodus-private content" ;;
    */private/nodus/*)           refuse "Nodus-private content" ;;
esac

allowed=0
for root in /root/cordon-code-ws /root/cordon-repo /root/cordon-mainmerge \
            /root/cordon-langexec /root/cordon-mind /root/cordon-nova-ws \
            /root/cordon-seal-ws /root/cordon-webgate-ws /root/cordon-affect-ws \
            /root/modula-latest /root/modula /root/modula-native \
            /root/modula-mod /root/greenfield-deployments; do
    case "$path" in
        "$root"/*) allowed=1 ;;
    esac
done
[ "$allowed" = 1 ] || refuse "outside the allowlisted roots: $path"
[ -f "$path" ] || { echo "NOT A FILE: $path" >&2; exit 4; }

sum=$(sha256sum "$path" | cut -d' ' -f1)
echo "path: $path"
echo "sha256: $sum"
cat "$path"
