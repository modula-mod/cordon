#!/usr/bin/env bash
# restore_state.sh SNAPSHOT.tar.gz — verified, atomic restore of Cordon One state.
#
# Verifies the snapshot archive SHA-256 (SNAPSHOT.tar.gz.sha256), extracts to a
# staging directory, verifies every state file against the embedded
# MANIFEST.sha256 and checks CNOD/CINF magic bytes, then atomically swaps the
# staged tree into STATE_DIR. The previous state is kept as
# STATE_DIR.pre-restore-<timestamp> for rollback.
#
#   STATE_DIR  default /var/lib/cordon-one
#   SERVICE    systemd unit stopped during restore and started after if it was
#              active (default cordon-one; SERVICE= to skip)
#   OWNER      chown restored tree to this user:group (default: keep existing
#              STATE_DIR owner when run as root)
set -euo pipefail
SNAP="${1:-}"
[ -n "$SNAP" ] && [ -f "$SNAP" ] || { echo "usage: restore_state.sh SNAPSHOT.tar.gz" >&2; exit 2; }
STATE_DIR="${STATE_DIR:-/var/lib/cordon-one}"
SERVICE="${SERVICE-cordon-one}"

SNAP_DIR="$(cd "$(dirname "$SNAP")" && pwd)"
SNAP_BASE="$(basename "$SNAP")"
if [ -f "$SNAP_DIR/$SNAP_BASE.sha256" ]; then
  ( cd "$SNAP_DIR" && sha256sum -c --strict "$SNAP_BASE.sha256" ) || { echo "restore_state: archive checksum FAILED" >&2; exit 1; }
else
  echo "restore_state: warning: no $SNAP_BASE.sha256 next to snapshot; relying on embedded manifest" >&2
fi

PARENT="$(dirname "$STATE_DIR")"
mkdir -p "$PARENT"
STAGE="$(mktemp -d "$PARENT/.cordon-restore.XXXXXX")"
trap 'rm -rf "$STAGE"' EXIT
tar -C "$STAGE" -xzf "$SNAP"
TOP="$(find "$STAGE" -mindepth 1 -maxdepth 1 -type d | head -n 1)"
[ -n "$TOP" ] && [ -d "$TOP/state" ] && [ -f "$TOP/MANIFEST.sha256" ] || { echo "restore_state: malformed snapshot" >&2; exit 1; }

( cd "$TOP/state" && sha256sum -c --strict "$TOP/MANIFEST.sha256" ) || { echo "restore_state: state file checksum FAILED" >&2; exit 1; }
# Every file present must be listed, and magic bytes must match the format.
while IFS= read -r f; do
  rel="./${f#"$TOP/state/"}"
  grep -q "  ${rel}\$" "$TOP/MANIFEST.sha256" || { echo "restore_state: unlisted file $rel" >&2; exit 1; }
  case "$f" in
    *.cnod) head -c 5 "$f" | grep -q '^CNOD1' || { echo "restore_state: bad CNOD magic in $rel" >&2; exit 1; } ;;
    *.cinf) head -c 4 "$f" | grep -q '^CINF' || { echo "restore_state: bad CINF magic in $rel" >&2; exit 1; } ;;
  esac
done < <(find "$TOP/state" -type f ! -name '.rejected_session_id')
echo "restore_state: snapshot verified ($(grep -c . "$TOP/MANIFEST.sha256") files)"

was_active=0
if [ -n "$SERVICE" ] && command -v systemctl >/dev/null 2>&1 && systemctl is-active --quiet "$SERVICE" 2>/dev/null; then
  was_active=1
  systemctl stop "$SERVICE"
fi

if [ "$(id -u)" = 0 ] && [ -d "$STATE_DIR" ]; then
  chown -R "${OWNER:-$(stat -c %U:%G "$STATE_DIR")}" "$TOP/state"
fi
TS="$(date -u +%Y%m%dT%H%M%SZ)"
if [ -d "$STATE_DIR" ]; then
  mv "$STATE_DIR" "$STATE_DIR.pre-restore-$TS"
  echo "restore_state: previous state kept at $STATE_DIR.pre-restore-$TS"
fi
mv "$TOP/state" "$STATE_DIR"
echo "restore_state: restored $SNAP -> $STATE_DIR"

if [ "$was_active" = 1 ]; then
  systemctl start "$SERVICE"
  echo "restore_state: restarted $SERVICE"
fi
