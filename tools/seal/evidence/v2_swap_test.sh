#!/bin/bash
# Cordon Seal v2 — swap-between-verify-and-load demonstration (scratch only).
# Proves: once the released snapshot is bind-mounted read-only over the
# load path, replacing the underlying canonical file afterwards has NO
# effect on the bytes read through the serving mount — they remain the
# seal-bound snapshot bytes. Uses a scratch canonical dir in /tmp; the
# live artefact is never touched. (The serving account's own attempt to
# perform such a swap is separately denied — see v2-negative-suite.log.)
SNAP=/srv/cordon-one/verified/802001d1d64c2178e3c926351a55bdb474dbf0e9c1cb7cb86db1092ad6ef83b7
SEALHASH=$(python3 -c "
import json
s=json.load(open('/srv/cordon-one/seal/s90163.canonical.seal.json'))
print([f['sha256'] for f in s['body']['artefact']['files'] if f['name']=='model.cinf'][0])")
echo "seal-bound model.cinf sha256: $SEALHASH"
rm -rf /tmp/swaptest; mkdir -p /tmp/swaptest/canonical
cp -a /srv/cordon-one/checkpoints/v1/s90163/. /tmp/swaptest/canonical/
printf 'DECOY-BYTES-NOT-THE-MODEL' > /tmp/swaptest/canonical/model.cinf
chmod 777 /tmp/swaptest
echo "scratch canonical model.cinf starts as a decoy: $(sha256sum /tmp/swaptest/canonical/model.cinf | cut -c1-16)"
runuser -u cordon-serve -- /srv/cordon-one/seal/bin/unshare --user --map-root-user --mount /bin/bash -c "
mount --make-rprivate /
mount --bind $SNAP /tmp/swaptest/canonical
mount -o remount,ro,bind /tmp/swaptest/canonical
echo INSIDE-BEFORE-SWAP: \$(sha256sum /tmp/swaptest/canonical/model.cinf | cut -d' ' -f1)
echo \$\$ > /tmp/swaptest/nspid
exec sleep 45" > /tmp/swaptest/inside.log 2>&1 &
sleep 3
NSPID=$(cat /tmp/swaptest/nspid)
cat /tmp/swaptest/inside.log
echo "--- root swaps the underlying canonical file NOW ---"
printf 'SWAPPED-AFTER-VERIFY' > /tmp/swaptest/canonical/model.cinf
echo "on-disk canonical now: $(sha256sum /tmp/swaptest/canonical/model.cinf | cut -c1-16)"
echo "--- read through the serving mount (nsenter) ---"
nsenter -t "$NSPID" -m sha256sum /tmp/swaptest/canonical/model.cinf
echo "seal-bound: $SEALHASH"
kill "$NSPID" 2>/dev/null; sleep 1
rm -rf /tmp/swaptest
echo "SWAP-TEST-DONE"
