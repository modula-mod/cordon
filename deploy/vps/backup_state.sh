#!/usr/bin/env bash
# backup_state.sh [BACKUP_DIR] — atomic, timestamped snapshot of Cordon One
# durable state (CNOD Nodus memory + CINF persistent sessions) with a SHA-256
# manifest.
#
#   STATE_DIR   default /var/lib/cordon-one
#   BACKUP_DIR  default $STATE_DIR/../cordon-one-backups (or first argument)
#   SERVICE     systemd unit to quiesce during the snapshot (default cordon-one;
#               set SERVICE= to skip). The unit is stopped only if it is active
#               and restarted afterwards.
#   KEEP        number of snapshots to retain (default 14; 0 = keep all)
#
# Output: BACKUP_DIR/cordon-one-state-<UTC timestamp>.tar.gz and matching .sha256
set -euo pipefail
STATE_DIR="${STATE_DIR:-/var/lib/cordon-one}"
BACKUP_DIR="${1:-${BACKUP_DIR:-$(dirname "$STATE_DIR")/cordon-one-backups}}"
SERVICE="${SERVICE-cordon-one}"
KEEP="${KEEP:-14}"

[ -d "$STATE_DIR" ] || { echo "backup_state: state dir $STATE_DIR not found" >&2; exit 1; }
mkdir -p "$BACKUP_DIR"
umask 0027

was_active=0
if [ -n "$SERVICE" ] && command -v systemctl >/dev/null 2>&1 && systemctl is-active --quiet "$SERVICE" 2>/dev/null; then
  was_active=1
  echo "backup_state: stopping $SERVICE for a consistent snapshot"
  systemctl stop "$SERVICE"
fi
restart_if_needed() { if [ "$was_active" = 1 ]; then systemctl start "$SERVICE" || true; fi; }
trap restart_if_needed EXIT

TS="$(date -u +%Y%m%dT%H%M%SZ)"
NAME="cordon-one-state-$TS"
TMP="$(mktemp -d "$BACKUP_DIR/.tmp-$NAME.XXXXXX")"
STAGE="$TMP/$NAME"
mkdir -p "$STAGE/state"

# Copy state, then hash every file.
cp -a "$STATE_DIR/." "$STAGE/state/"
( cd "$STAGE/state" && find . -type f ! -name '.rejected_session_id' -print0 | sort -z | xargs -0 -r sha256sum > "$STAGE/MANIFEST.sha256" )

# Record magic of each state file for operator inspection.
{
  echo "# snapshot $NAME of $STATE_DIR"
  ( cd "$STAGE/state" && find . -type f | sort | while read -r f; do
      magic="$(head -c 5 "$f" | tr -c '[:print:]' '.')"
      echo "$f magic=$magic bytes=$(stat -c %s "$f")"
    done )
} > "$STAGE/CONTENTS.txt"

tar -C "$TMP" -czf "$TMP/$NAME.tar.gz" "$NAME"
( cd "$TMP" && sha256sum "$NAME.tar.gz" > "$NAME.tar.gz.sha256" )
mv -f "$TMP/$NAME.tar.gz" "$BACKUP_DIR/$NAME.tar.gz"
mv -f "$TMP/$NAME.tar.gz.sha256" "$BACKUP_DIR/$NAME.tar.gz.sha256"
rm -rf "$TMP"

if [ "$KEEP" -gt 0 ] 2>/dev/null; then
  ls -1t "$BACKUP_DIR"/cordon-one-state-*.tar.gz 2>/dev/null | tail -n +"$((KEEP + 1))" | while read -r old; do
    rm -f "$old" "$old.sha256"
  done
fi
echo "backup_state: wrote $BACKUP_DIR/$NAME.tar.gz"
