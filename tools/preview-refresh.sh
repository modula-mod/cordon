#!/bin/bash
# Cordon One preview checkpoint refresh (see docs/v1/PREVIEW-REFRESH.md).
# Usage: preview-refresh.sh <step>
# Promotes the preview to a VERIFIED, SCORED checkpoint only if its
# tool-assisted strict score does not regress vs the currently served one
# (scores read from the ledger TSV, the machine-readable companion of
# docs/v1/MEASUREMENTS.md). On any failure after the service change it
# rolls the served step back. Never touches the trainer or its store:
# the trainer checkpoint store is only READ (copied from).
set -euo pipefail
STEP="${1:?usage: preview-refresh.sh <step>}"
SRC_STORE=/workspace/cordon-one-v1/checkpoints/v1
DST_STORE=/srv/cordon-one/checkpoints/v1
LEDGER=/srv/cordon-one/docs/v1/evidence/scores-ledger.tsv
UNIT=/etc/systemd/system/cordon-one.service

[ -d "$SRC_STORE/s$STEP" ] || { echo "no such checkpoint: s$STEP"; exit 1; }
[ -f "$SRC_STORE/s$STEP/verified" ] || { echo "s$STEP is not verified"; exit 1; }
(cd "$SRC_STORE/s$STEP" && sha256sum -c SHA256SUMS.txt >/dev/null) || { echo "s$STEP checksum failure"; exit 1; }

SERVED=$(sed -n 's/.*cordon-one \([0-9][0-9]*\).*/\1/p' "$UNIT" | head -1)
score_of() { awk -F'\t' -v s="$1" '$1==s{print $4}' "$LEDGER" | tail -1; }
NEW_A=$(score_of "$STEP"); OLD_A=$(score_of "$SERVED")
[ -n "$NEW_A" ] || { echo "s$STEP has no ledger score row - score it first"; exit 1; }
[ -n "$OLD_A" ] || { echo "served s$SERVED has no ledger score row"; exit 1; }
echo "tool-assisted: served s$SERVED=$OLD_A  candidate s$STEP=$NEW_A"
[ "$NEW_A" -ge "$OLD_A" ] || { echo "REGRESSION - not promoting"; exit 1; }

if [ ! -d "$DST_STORE/s$STEP" ]; then
  cp -a "$SRC_STORE/s$STEP" "$DST_STORE/s$STEP"
fi
(cd "$DST_STORE/s$STEP" && sha256sum -c SHA256SUMS.txt >/dev/null)

# Update the UI strict-eval line in view.cor from the ledger and rebuild the
# app (Cordon) so the header scores match the newly served checkpoint.
row_of() { awk -F'\t' -v s="$1" '$1==s{print}' "$LEDGER" | tail -1; }
IFS=$'\t' read -r _ NN NT NA _NR _SHA <<< "$(row_of "$STEP")"
VIEW=/srv/cordon-one/one/v1/view.cor
cp -a "$VIEW" "$VIEW.bak-refresh"
cp -a /srv/cordon-one/build/cordon-one /srv/cordon-one/build/cordon-one.bak-refresh
sed -i "s/Strict eval, step [0-9]*: neural [0-9]*\/50 · neural-think [0-9]*\/50 · tool-assisted [0-9]*\/50/Strict eval, step $STEP: neural $NN\/50 · neural-think $NT\/50 · tool-assisted $NA\/50/" "$VIEW"
(cd /srv/cordon-one && nice -n 10 modula-agent-run ./build/cordon build core/contracts.cor core/ledger.cor core/nodus.cor core/aki.cor core/governor.cor core/mar.cor inf/inf_core.cor inf/inf_memory.cor inf/inf_ckpt.cor inf/inf_data.cor inf/inf_exec.cor inf/inf_collab.cor one/one_nodus.cor one/one_data.cor one/one_train.cor one/one_pointer.cor one/one_engine.cor one/one_server.cor one/one_rc5_data.cor dataset/cds_format.cor dataset/cds_import.cor dataset/cds_train.cor one/model01_inputs.cor one/model01_assist.cor one/v1/checkpoint.cor one/v1/state.cor one/v1/retrieve.cor one/v1/tools.cor tools/pandora_client.cor one/v1/pandora.cor one/v1/assistant.cor one/v1/view.cor one/v1/http.cor one/v1/server.cor -o build/cordon-one.new) || { echo "app rebuild failed - aborting before restart"; cp -a "$VIEW.bak-refresh" "$VIEW"; exit 1; }
mv /srv/cordon-one/build/cordon-one.new /srv/cordon-one/build/cordon-one

cp -a "$UNIT" "$UNIT.bak-refresh"
rollback() {
  echo "verification failed - rolling back to s$SERVED"
  cp -a /srv/cordon-one/one/v1/view.cor.bak-refresh /srv/cordon-one/one/v1/view.cor || true
  cp -a /srv/cordon-one/build/cordon-one.bak-refresh /srv/cordon-one/build/cordon-one || true
  sed -i "s/cordon-one $STEP/cordon-one $SERVED/; s/checkpoint $STEP/checkpoint $SERVED/" "$UNIT"
  systemctl daemon-reload || true
  systemctl restart cordon-one.service || true
}
sed -i "s/cordon-one $SERVED/cordon-one $STEP/; s/checkpoint $SERVED/checkpoint $STEP/" "$UNIT"
systemctl daemon-reload
systemctl restart cordon-one.service
sleep 3
if systemctl is-active --quiet cordon-one.service && curl -s -o /dev/null http://127.0.0.1:18772/; then
  echo "REFRESHED: preview now serves s$STEP (was s$SERVED)"
else
  rollback
  exit 1
fi
