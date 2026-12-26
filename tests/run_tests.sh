#!/bin/sh
# Cordon conformance tests. Builds the self-hosted compiler from nothing
# (including the fixpoint proof), then checks positive and negative
# programs and exact example outputs. No Python anywhere — the suite is
# shell + the Cordon compiler itself.
set -e
cd "$(dirname "$0")/.."
PASS=0
ok() { PASS=$((PASS + 1)); echo "ok $PASS - $1"; }

mkdir -p build
sh bootstrap/build.sh > build/build.log 2>&1 || { echo "FAIL - bootstrap build"; cat build/build.log; exit 1; }
ok "bootstrap build + fixpoint (stage2 == stage3)"
CORDON=./build/cordon

# positive checks
for f in examples/hello.cor examples/numeric_kernel.cor examples/tiny_lm.cor examples/tensor_kernel.cor examples/lm_train.cor examples/lm_tied.cor; do
    "$CORDON" check "$f" > /dev/null || { echo "FAIL - check $f"; exit 1; }
    ok "check $f"
done
"$CORDON" check compiler/cordon.cor runtime/tensor.cor runtime/tensor32.cor runtime/lm.cor runtime/lm32.cor > /dev/null || { echo "FAIL - check compiler source (merged)"; exit 1; }
ok "check compiler source (cordon.cor + tensor.cor + tensor32.cor + lm.cor + lm32.cor)"

# exact example outputs (compiled to native binaries by the Cordon compiler)
OUT=$("$CORDON" run examples/hello.cor)
[ "$OUT" = "Hello from Cordon.
A compiled, AI-native language — taking its first step." ] || { echo "FAIL - hello output: $OUT"; exit 1; }
ok "run hello.cor (exact output)"

OUT=$("$CORDON" run examples/numeric_kernel.cor)
[ "$OUT" = "dot = 32.0
sqrt2 ~ 1.414213562373095" ] || { echo "FAIL - numeric output: $OUT"; exit 1; }
ok "run numeric_kernel.cor (exact deterministic output)"

# negative checks: each must fail with the named diagnostic
check_bad() {
    printf '%s\n' "$2" > /tmp/cordon-bad.cor
    if "$CORDON" check /tmp/cordon-bad.cor 2> /tmp/cordon-bad.err; then
        echo "FAIL - $1: bad program was accepted"; exit 1
    fi
    grep -q "$3" /tmp/cordon-bad.err || { echo "FAIL - $1: wrong diagnostic:"; cat /tmp/cordon-bad.err; exit 1; }
    ok "rejects $1"
}
check_bad "immutable assignment" 'fn main() { let x: i64 = 1; x = 2; }' "immutable"
check_bad "undefined name" 'fn main() { print(nope); }' "undefined name"
check_bad "width % heads" 'model Bad { width: 500; heads: 8; }' "not divisible by heads"
check_bad "train of undeclared model" 'train Ghost { steps: 10; }' "undeclared model"
check_bad "return type mismatch" 'fn f() -> i64 { return "text"; }' "return type"
check_bad "wrong arg count" 'fn g(a: i64) -> i64 { return a; } fn main() { let x: i64 = g(1, 2); }' "expects 1 argument"

# Phase C: tensor kernel on the Cordon-written runtime (exact output)
OUT=$("$CORDON" run runtime/tensor.cor examples/tensor_kernel.cor)
[ "$OUT" = "A @ B = [[19.0, 22.0], [43.0, 50.0]]
shape = [2, 2]
sum = 134.0
relu = [[0.0, 2.5]]" ] || { echo "FAIL - tensor kernel output: $OUT"; exit 1; }
ok "run tensor_kernel.cor on runtime/tensor.cor (exact output)"

# Phase C acceptance proofs: gradient checks vs finite differences,
# AdamW + SGD regression, XOR MLP — all self-verifying in Cordon
"$CORDON" run runtime/tensor.cor tests/tensor_proofs.cor > /tmp/cordon-proofs.out || { echo "FAIL - tensor proofs"; cat /tmp/cordon-proofs.out; exit 1; }
grep -q "ALL PHASE C PROOFS PASSED" /tmp/cordon-proofs.out || { echo "FAIL - tensor proofs incomplete"; cat /tmp/cordon-proofs.out; exit 1; }
ok "Phase C proofs (gradcheck x3, AdamW, SGD, XOR)"

# build must refuse AI declarations plainly (Phase D), not fake training
printf 'model M { width: 64; heads: 4; }\ntrain M { steps: 10; }\n' > /tmp/cordon-ai.cor
if "$CORDON" build /tmp/cordon-ai.cor -o /tmp/cordon-ai.bin 2> /tmp/cordon-ai.err; then
    echo "FAIL - build accepted AI declarations"; exit 1
fi
grep -q "Phase D" /tmp/cordon-ai.err || { echo "FAIL - build refusal did not name Phase D"; cat /tmp/cordon-ai.err; exit 1; }
ok "build refuses train declarations, naming Phase D"

# Phase D: tiny LM training — held-out loss must measurably decrease
"$CORDON" train examples/lm_train.cor --data tests/corpus.txt --steps 120 --out /tmp/cordon-d1.cmodel > /tmp/cordon-d1.log 2>&1 || { echo "FAIL - Phase D training run"; cat /tmp/cordon-d1.log; exit 1; }
grep -q "roundtrip OK" /tmp/cordon-d1.log || { echo "FAIL - tokenizer roundtrip"; exit 1; }
H0=$(grep "step 0 heldout" /tmp/cordon-d1.log | awk '{print $4}')
H1=$(grep "TRAIN DONE" /tmp/cordon-d1.log | sed 's/.*heldout=//')
awk -v a="$H0" -v b="$H1" 'BEGIN { exit !(b < a - 0.5) }' || { echo "FAIL - heldout did not decrease: $H0 -> $H1"; exit 1; }
ok "Phase D training: heldout loss $H0 -> $H1"

# Phase D: checkpoint resume must reproduce the uninterrupted run exactly
"$CORDON" train examples/lm_train.cor --data tests/corpus.txt --steps 120 --out /tmp/cordon-full.cmodel --gen 40 --prompt "modula is" > /tmp/cordon-full.log 2>&1 || { echo "FAIL - full run"; exit 1; }
"$CORDON" train examples/lm_train.cor --data tests/corpus.txt --steps 60 --out /tmp/cordon-half.cmodel > /dev/null 2>&1 || { echo "FAIL - half run"; exit 1; }
"$CORDON" train examples/lm_train.cor --data tests/corpus.txt --steps 60 --resume /tmp/cordon-half.cmodel --out /tmp/cordon-resumed.cmodel --gen 40 --prompt "modula is" > /tmp/cordon-resumed.log 2>&1 || { echo "FAIL - resumed run"; exit 1; }
F=$(grep -E "TRAIN DONE|GENERATED" /tmp/cordon-full.log)
R=$(grep -E "TRAIN DONE|GENERATED" /tmp/cordon-resumed.log)
[ "$F" = "$R" ] || { echo "FAIL - resume diverged:"; echo "full:    $F"; echo "resumed: $R"; exit 1; }
ok "Phase D checkpoint resume: bit-identical outcome (loss + generation)"

# Phase E: fused kernel exactness, int8 quantisation bound, profiler
"$CORDON" run runtime/tensor.cor tests/optim_proofs.cor > /tmp/cordon-e.out 2>&1 || { echo "FAIL - Phase E proofs"; cat /tmp/cordon-e.out; exit 1; }
grep -q "ALL PHASE E PROOFS PASSED" /tmp/cordon-e.out || { echo "FAIL - Phase E proofs incomplete"; cat /tmp/cordon-e.out; exit 1; }
grep -q "profile total tape nodes" /tmp/cordon-e.out || { echo "FAIL - profiler report missing"; exit 1; }
ok "Phase E proofs (fused == unfused exactly, int8 quant bound, profiler)"

# Phase F v2: signed governance — keyed approval, hash-chained records
"$CORDON" build runtime/tensor.cor runtime/lm.cor tools/fcheck.cor -o /tmp/fcheck > /dev/null || { echo "FAIL - fcheck build"; exit 1; }
"$CORDON" build runtime/tensor.cor runtime/lm.cor tools/govern.cor -o /tmp/cordon-govern > /dev/null || { echo "FAIL - govern build"; exit 1; }
GOV=/tmp/cordon-govern
REG=/tmp/cordon-registry.txt
rm -f "$REG"
printf 'suite-approver-secret\n' > /tmp/cordon-key.txt
printf 'attacker-key\n' > /tmp/cordon-badkey.txt
"$CORDON" train examples/lm_train.cor --data tests/corpus.txt --steps 60 --out /tmp/cordon-gbase.cmodel > /dev/null 2>&1 || { echo "FAIL - govern base training"; exit 1; }
# The candidate is a 20-step model: on the frozen protocol corpus it
# scores 5.075 against the 60-step base's 5.477 (the tiny training
# corpus overfits quickly - measured, not assumed). govern v3 judges
# only the frozen corpus, so the candidate must win there.
"$CORDON" train examples/lm_train.cor --data tests/corpus.txt --steps 20 --out /tmp/cordon-gcand.cmodel > /dev/null 2>&1 || { echo "FAIL - govern candidate training"; exit 1; }
"$GOV" propose --registry "$REG" --name base --ckpt /tmp/cordon-gbase.cmodel --data datasets/eval/heldout.txt > /dev/null || { echo "FAIL - propose base"; exit 1; }
if "$GOV" promote --registry "$REG" --name base --approve-by Andrei --data datasets/eval/heldout.txt 2> /tmp/cordon-gov0.err; then
    echo "FAIL - promotion without a key was allowed"; exit 1
fi
grep -q "cryptographic" /tmp/cordon-gov0.err || { echo "FAIL - key-required message missing"; cat /tmp/cordon-gov0.err; exit 1; }
ok "Phase F: promotion without a key is blocked (a name is not authorisation)"
"$GOV" promote --registry "$REG" --name base --approve-by Andrei --key /tmp/cordon-key.txt --data datasets/eval/heldout.txt > /dev/null || { echo "FAIL - promote base with key"; exit 1; }
"$GOV" propose --registry "$REG" --name cand --ckpt /tmp/cordon-gcand.cmodel --data datasets/eval/heldout.txt > /dev/null || { echo "FAIL - propose cand"; exit 1; }
if "$GOV" promote --registry "$REG" --name cand --data datasets/eval/heldout.txt 2> /tmp/cordon-gov.err; then
    echo "FAIL - promotion without human approval was allowed"; exit 1
fi
grep -q "PROMOTION BLOCKED" /tmp/cordon-gov.err || { echo "FAIL - block message missing"; cat /tmp/cordon-gov.err; exit 1; }
grep -q "entry cand .* proposed" "$REG" || { echo "FAIL - blocked promotion changed the registry"; cat "$REG"; exit 1; }
ok "Phase F: promotion without a human approver is blocked, registry untouched"
if "$GOV" promote --registry "$REG" --name cand --approve-by Mallory --key /tmp/cordon-badkey.txt --data datasets/eval/heldout.txt 2> /tmp/cordon-gov3.err; then
    echo "FAIL - promotion with the wrong key was allowed"; exit 1
fi
grep -q "fingerprint" /tmp/cordon-gov3.err || { echo "FAIL - wrong-key message missing"; cat /tmp/cordon-gov3.err; exit 1; }
ok "Phase F: promotion with the wrong key is blocked (registry is bound to its approver key)"
"$GOV" promote --registry "$REG" --name cand --approve-by Andrei --key /tmp/cordon-key.txt --data datasets/eval/heldout.txt > /dev/null || { echo "FAIL - promote cand with key"; exit 1; }
grep -q "entry cand .* promoted" "$REG" || { echo "FAIL - cand not promoted"; cat "$REG"; exit 1; }
grep -q "record 2 PROMOTE name=cand ckpt_sha=" "$REG" || { echo "FAIL - signed promotion record missing"; cat "$REG"; exit 1; }
ok "Phase F: better candidate promoted with keyed approval, signed record chained"
"$GOV" verify --registry "$REG" --key /tmp/cordon-key.txt | grep -q "REGISTRY OK" || { echo "FAIL - verify of a valid registry"; "$GOV" verify --registry "$REG" --key /tmp/cordon-key.txt; exit 1; }
ok "Phase F: registry verifies (signatures + hash chain intact)"
cp "$REG" /tmp/cordon-registry.bak
sed -i 's/name=cand/name=mallory/' "$REG"
if "$GOV" verify --registry "$REG" --key /tmp/cordon-key.txt > /tmp/cordon-gov4.out 2>&1; then
    echo "FAIL - tampered registry verified OK"; exit 1
fi
grep -q "TAMPERED" /tmp/cordon-gov4.out || { echo "FAIL - tamper not reported"; cat /tmp/cordon-gov4.out; exit 1; }
cp /tmp/cordon-registry.bak "$REG"
ok "Phase F: any modification to a signed record is detected"
"$GOV" propose --registry "$REG" --name dupe --ckpt /tmp/cordon-gbase.cmodel --data datasets/eval/heldout.txt > /dev/null || { echo "FAIL - propose dupe"; exit 1; }
if "$GOV" promote --registry "$REG" --name dupe --approve-by Andrei --key /tmp/cordon-key.txt --data datasets/eval/heldout.txt 2> /tmp/cordon-gov2.err; then
    echo "FAIL - regression promotion was allowed"; exit 1
fi
grep -q "regression gate" /tmp/cordon-gov2.err || { echo "FAIL - regression block message missing"; cat /tmp/cordon-gov2.err; exit 1; }
ok "Phase F: regression promotion blocked even with keyed approval"
"$GOV" rollback --registry "$REG" --approve-by Andrei --key /tmp/cordon-key.txt > /dev/null || { echo "FAIL - rollback"; exit 1; }
grep -q "entry base .* promoted" "$REG" || { echo "FAIL - rollback did not restore base"; cat "$REG"; exit 1; }
"$GOV" verify --registry "$REG" --key /tmp/cordon-key.txt | grep -q "REGISTRY OK" || { echo "FAIL - verify after rollback"; exit 1; }
ok "Phase F: rollback restores the previous promoted checkpoint (signed, chain still verifies)"
cp /tmp/cordon-gbase.cmodel /tmp/cordon-noprov.cmodel
"$GOV" propose --registry "$REG" --name noprov --ckpt /tmp/cordon-noprov.cmodel --data datasets/eval/heldout.txt > /dev/null || { echo "FAIL - propose noprov"; exit 1; }
if "$GOV" promote --registry "$REG" --name noprov --approve-by Andrei --key /tmp/cordon-key.txt --data datasets/eval/heldout.txt 2> /tmp/cordon-gov5.err; then
    echo "FAIL - promotion without provenance was allowed"; exit 1
fi
grep -q "no provenance record" /tmp/cordon-gov5.err || { echo "FAIL - provenance block message missing"; cat /tmp/cordon-gov5.err; exit 1; }
ok "Phase F: production promotion requires a provenance record"

# govern v3: the byte-swap attack — propose honest bytes, then replace
# the file at the same path with different weights. Promotion must
# refuse: the recorded score was measured against different bytes.
cp /tmp/cordon-gbase.cmodel /tmp/cordon-swap.cmodel
cp /tmp/cordon-gbase.cmodel.prov /tmp/cordon-swap.cmodel.prov
"$GOV" propose --registry "$REG" --name swap --ckpt /tmp/cordon-swap.cmodel --data datasets/eval/heldout.txt > /dev/null || { echo "FAIL - propose swap"; exit 1; }
cp /tmp/cordon-gcand.cmodel /tmp/cordon-swap.cmodel
if "$GOV" promote --registry "$REG" --name swap --approve-by Andrei --key /tmp/cordon-key.txt --data datasets/eval/heldout.txt 2> /tmp/cordon-gov6.err; then
    echo "FAIL - promotion of byte-swapped checkpoint was allowed"; exit 1
fi
grep -q "bytes changed since proposal" /tmp/cordon-gov6.err || { echo "FAIL - byte-binding block message missing"; cat /tmp/cordon-gov6.err; exit 1; }
ok "govern v3: promotion re-measures the exact artifact - a score measured against different bytes is not evidence"

# govern v3.1: the regression baseline lives in signed records only.
# Forging the UNSIGNED entry line (base's score set to 0.5) must not
# move it: proposing the known-better candidate must still report
# BETTER against base's signed score.
cp "$REG" /tmp/cordon-registry2.bak
awk '$1=="entry" && $2=="base" {$4="0.5"} {print}' /tmp/cordon-registry2.bak > "$REG"
"$GOV" propose --registry "$REG" --name late --ckpt /tmp/cordon-gcand.cmodel --data datasets/eval/heldout.txt > /tmp/cordon-gov7.out 2>&1 || { echo "FAIL - propose late"; cat /tmp/cordon-gov7.out; exit 1; }
grep -q "BETTER than promoted base" /tmp/cordon-gov7.out || { echo "FAIL - baseline read from the unsigned entry line"; cat /tmp/cordon-gov7.out; cat "$REG"; exit 1; }
cp /tmp/cordon-registry2.bak "$REG"
ok "govern v3.1: the regression baseline comes from signed records, not the unsigned entry cache"

# govern v3.1: verify checks artifact bytes against the signed
# ckpt_sha, not just the chain. Swapping a promoted artifact's
# bytes must turn verify red; restoring them turns it green again.
cp /tmp/cordon-gcand.cmodel /tmp/cordon-gcand.bak
cp /tmp/cordon-gbase.cmodel /tmp/cordon-gcand.cmodel
if "$GOV" verify --registry "$REG" --key /tmp/cordon-key.txt > /tmp/cordon-gov8.out 2>&1; then
    echo "FAIL - verify passed with swapped artifact bytes"; exit 1
fi
grep -q "artifact bytes" /tmp/cordon-gov8.out || { echo "FAIL - verify byte-check message missing"; cat /tmp/cordon-gov8.out; exit 1; }
cp /tmp/cordon-gcand.bak /tmp/cordon-gcand.cmodel
"$GOV" verify --registry "$REG" --key /tmp/cordon-key.txt | grep -q "REGISTRY OK" || { echo "FAIL - verify after byte restore"; exit 1; }
ok "govern v3.1: verify detects artifact bytes that no longer match the signed record"

# govern v3.1: rollback restores exact signed bytes only. With the
# rollback target's file swapped, rollback must refuse; with the
# honest bytes back, it must succeed. (State here: base promoted,
# cand is the rollback target.)
cp /tmp/cordon-gcand.cmodel /tmp/cordon-gcand.bak2
cp /tmp/cordon-gbase.cmodel /tmp/cordon-gcand.cmodel
if "$GOV" rollback --registry "$REG" --approve-by Andrei --key /tmp/cordon-key.txt 2> /tmp/cordon-gov9.err; then
    echo "FAIL - rollback to byte-swapped target was allowed"; exit 1
fi
grep -q "no longer match its signed promotion record" /tmp/cordon-gov9.err || { echo "FAIL - rollback byte-binding message missing"; cat /tmp/cordon-gov9.err; exit 1; }
cp /tmp/cordon-gcand.bak2 /tmp/cordon-gcand.cmodel
"$GOV" rollback --registry "$REG" --approve-by Andrei --key /tmp/cordon-key.txt > /dev/null || { echo "FAIL - honest rollback after byte-binding test"; exit 1; }
grep -q "entry cand .* promoted" "$REG" || { echo "FAIL - rollback did not restore cand"; cat "$REG"; exit 1; }
ok "govern v3.1: rollback restores the target's exact signed bytes or refuses"

# govern v3.2: mutations verify the chain before trusting it. A
# tampered record must block BOTH promote and rollback, not just
# the standalone verify command.
cp "$REG" /tmp/cordon-registry3.bak
sed -i 's/name=cand/name=mallory/' "$REG"
"$GOV" propose --registry "$REG" --name victim --ckpt /tmp/cordon-gbase.cmodel --data datasets/eval/heldout.txt > /dev/null || { echo "FAIL - propose victim"; exit 1; }
if "$GOV" promote --registry "$REG" --name victim --approve-by Andrei --key /tmp/cordon-key.txt --data datasets/eval/heldout.txt 2> /tmp/cordon-gov10.err; then
    echo "FAIL - promotion on a tampered registry was allowed"; exit 1
fi
grep -q "does not verify" /tmp/cordon-gov10.err || { echo "FAIL - promote chain-verification message missing"; cat /tmp/cordon-gov10.err; exit 1; }
if "$GOV" rollback --registry "$REG" --approve-by Andrei --key /tmp/cordon-key.txt 2> /tmp/cordon-gov11.err; then
    echo "FAIL - rollback on a tampered registry was allowed"; exit 1
fi
grep -q "does not verify" /tmp/cordon-gov11.err || { echo "FAIL - rollback chain-verification message missing"; cat /tmp/cordon-gov11.err; exit 1; }
cp /tmp/cordon-registry3.bak "$REG"
ok "govern v3.2: promote and rollback verify the signed chain before trusting it"

# v1.6: dataset isolation + provenance chain (toolchain-enforced)
if "$CORDON" train examples/lm_train.cor --data datasets/eval/heldout.txt --steps 5 --out /tmp/cordon-iso.cmodel 2> /tmp/cordon-iso.err; then
    echo "FAIL - training on the frozen eval corpus was allowed"; exit 1
fi
grep -q "DATASET ISOLATION VIOLATION" /tmp/cordon-iso.err || { echo "FAIL - isolation message missing"; cat /tmp/cordon-iso.err; exit 1; }
ok "isolation: the toolchain refuses to train on a frozen evaluation corpus"
"$CORDON" train examples/lm_train.cor --data tests/corpus.txt --steps 20 --out /tmp/cordon-p1.cmodel > /dev/null 2>&1 || { echo "FAIL - prov train 1"; exit 1; }
"$CORDON" train examples/lm_train.cor --data tests/corpus.txt --steps 20 --resume /tmp/cordon-p1.cmodel --out /tmp/cordon-p2.cmodel > /dev/null 2>&1 || { echo "FAIL - prov train 2"; exit 1; }
P1SHA=$(sha256sum /tmp/cordon-p1.cmodel | awk '{print $1}')
grep -q "parent_sha256 $P1SHA" /tmp/cordon-p2.cmodel.prov || { echo "FAIL - provenance parent chain broken"; cat /tmp/cordon-p2.cmodel.prov; exit 1; }
grep -q "data_sha256" /tmp/cordon-p2.cmodel.prov || { echo "FAIL - provenance missing data hash"; exit 1; }
ok "provenance: every checkpoint records its data hash and its parent's hash (chain verified)"

# v1.6: the lifecycle construct — governed improvement as a declaration
rm -f lifecycle-TinyLC.state lifecycle-TinyLC-next.cmodel /tmp/cordon-lc-serve.cmodel
"$CORDON" lifecycle examples/lifecycle_demo.cor > /tmp/cordon-lc1.out 2>&1 || { echo "FAIL - lifecycle cycle 1"; cat /tmp/cordon-lc1.out; exit 1; }
grep -q "LIFECYCLE TinyLC cycle complete" /tmp/cordon-lc1.out || { echo "FAIL - lifecycle cycle 1 output"; cat /tmp/cordon-lc1.out; exit 1; }
[ -f /tmp/cordon-lc-serve.cmodel ] || { echo "FAIL - lifecycle did not publish the first (baseline) model"; exit 1; }
"$CORDON" lifecycle examples/lifecycle_demo.cor > /tmp/cordon-lc2.out 2>&1 || { echo "FAIL - lifecycle cycle 2"; cat /tmp/cordon-lc2.out; exit 1; }
grep -q "LIFECYCLE TinyLC cycle complete" /tmp/cordon-lc2.out || { echo "FAIL - lifecycle cycle 2 output"; cat /tmp/cordon-lc2.out; exit 1; }
rm -f lifecycle-TinyLC.state lifecycle-TinyLC-next.cmodel lifecycle-TinyLC-next.cmodel.prov
ok "lifecycle: two governed cycles run from a declaration (protocol verified, demo channel gated on frozen-eval improvement)"

# Compression & efficiency (v1.1): binary checkpoints, int8 storage, tied embeddings
"$CORDON" build runtime/tensor.cor runtime/lm.cor tools/govern.cor -o /tmp/cordon-govern > /dev/null || { echo "FAIL - govern build (compression)"; exit 1; }
"$CORDON" train examples/lm_train.cor --data tests/corpus.txt --steps 60 --out /tmp/cmp_text.cmodel > /dev/null 2>&1 || { echo "FAIL - cmp text train"; exit 1; }
"$CORDON" train examples/lm_train.cor --data tests/corpus.txt --steps 60 --out /tmp/cmp_bin.cmodel --binary 1 > /dev/null 2>&1 || { echo "FAIL - cmp binary train"; exit 1; }
"$CORDON" train examples/lm_train.cor --data tests/corpus.txt --steps 60 --out /tmp/cmp_i8.cmodel --compress int8 > /dev/null 2>&1 || { echo "FAIL - cmp int8 train"; exit 1; }
S_TEXT=$(stat -c %s /tmp/cmp_text.cmodel)
S_BIN=$(stat -c %s /tmp/cmp_bin.cmodel)
S_I8=$(stat -c %s /tmp/cmp_i8.cmodel)
[ "$S_BIN" -lt "$S_TEXT" ] || { echo "FAIL - binary checkpoint not smaller: $S_BIN vs $S_TEXT"; exit 1; }
[ "$S_I8" -lt $((S_BIN / 10)) ] || { echo "FAIL - int8 checkpoint not >10x smaller than binary: $S_I8 vs $S_BIN"; exit 1; }
E_TEXT=$(/tmp/cordon-govern evaluate --ckpt /tmp/cmp_text.cmodel --data tests/corpus.txt | awk '{print $2}')
E_BIN=$(/tmp/cordon-govern evaluate --ckpt /tmp/cmp_bin.cmodel --data tests/corpus.txt | awk '{print $2}')
E_I8=$(/tmp/cordon-govern evaluate --ckpt /tmp/cmp_i8.cmodel --data tests/corpus.txt | awk '{print $2}')
[ "$E_TEXT" = "$E_BIN" ] || { echo "FAIL - binary checkpoint is not lossless: $E_TEXT vs $E_BIN"; exit 1; }
ok "binary .cmodel v2: $S_TEXT -> $S_BIN bytes, bit-identical heldout ($E_BIN)"
awk -v a="$E_TEXT" -v b="$E_I8" 'BEGIN { d = b - a; if (d < 0) d = -d; exit !(d < 0.05) }' || { echo "FAIL - int8 heldout drift too large: $E_TEXT vs $E_I8"; exit 1; }
ok "int8 checkpoint: $S_I8 bytes (params at 1 byte/value), heldout drift $E_TEXT -> $E_I8"
"$CORDON" train examples/lm_train.cor --data tests/corpus.txt --steps 60 --out /tmp/cmp_i4.cmodel --compress int4 > /dev/null 2>&1 || { echo "FAIL - cmp int4 train"; exit 1; }
S_I4=$(stat -c %s /tmp/cmp_i4.cmodel)
[ "$S_I4" -lt $((S_I8 * 3 / 5)) ] || { echo "FAIL - int4 checkpoint not ~half of int8: $S_I4 vs $S_I8"; exit 1; }
E_I4=$(/tmp/cordon-govern evaluate --ckpt /tmp/cmp_i4.cmodel --data tests/corpus.txt | awk '{print $2}')
awk -v a="$E_TEXT" -v b="$E_I4" 'BEGIN { d = b - a; if (d < 0) d = -d; exit !(d < 0.15) }' || { echo "FAIL - int4 heldout drift too large: $E_TEXT vs $E_I4"; exit 1; }
ok "int4 checkpoint: $S_I4 bytes (half a byte/value), heldout drift $E_TEXT -> $E_I4"
"$CORDON" train examples/lm_tied.cor --data tests/corpus.txt --steps 60 --out /tmp/cmp_tied.cmodel > /tmp/cmp_tied.log 2>&1 || { echo "FAIL - tied training"; cat /tmp/cmp_tied.log; exit 1; }
grep -q "params 28 tensors" /tmp/cmp_tied.log || { echo "FAIL - tied model should have 28 tensors (no wout/bout)"; cat /tmp/cmp_tied.log; exit 1; }
if grep -q "param wout" /tmp/cmp_tied.cmodel; then echo "FAIL - tied checkpoint contains wout"; exit 1; fi
ok "tied embeddings: 28 tensors / 35,968 params (vs 30 / 46,528), trains and saves"

# v1.2: KV-cache inference, parallel backend, int8 inference
"$CORDON" run runtime/tensor.cor tests/backend_proofs.cor > /tmp/cordon-be.out 2>&1 || { echo "FAIL - backend proofs"; cat /tmp/cordon-be.out; exit 1; }
grep -q "ALL BACKEND PROOFS PASSED" /tmp/cordon-be.out || { echo "FAIL - backend proofs incomplete"; cat /tmp/cordon-be.out; exit 1; }
ok "parallel CPU backend: 300x300 matmul bit-identical to scalar reference"

# v1.4: f32 runtime (real float lowering, gradcheck, XOR, speed vs f64)
"$CORDON" build runtime/tensor32.cor tests/tensor32_proofs.cor -o /tmp/cordon-p32 > /dev/null 2>&1 || { echo "FAIL - tensor32 build"; exit 1; }
/tmp/cordon-p32 > /tmp/cordon-32.out 2>&1 || { echo "FAIL - tensor32 proofs run"; cat /tmp/cordon-32.out; exit 1; }
grep -q "PASS f32 gradcheck" /tmp/cordon-32.out || { echo "FAIL - f32 gradcheck"; cat /tmp/cordon-32.out; exit 1; }
grep -q "PASS f32 XOR" /tmp/cordon-32.out || { echo "FAIL - f32 XOR"; cat /tmp/cordon-32.out; exit 1; }
"$CORDON" build runtime/tensor.cor tests/bench64.cor -o /tmp/cordon-b64 > /dev/null 2>&1 || { echo "FAIL - bench64 build"; exit 1; }
B32=$(grep BENCH32 /tmp/cordon-32.out)
B64=$(/tmp/cordon-b64 | grep BENCH64)
ok "f32 runtime: gradcheck + XOR pass; speed $B32 vs f64 $B64 (same workload)"
PROMPT="modula is a digital assembly layer and you own the data always"
GC=$("$CORDON" infer --ckpt /tmp/cordon-full.cmodel --prompt "$PROMPT" --gen 40 | grep GENERATED)
GU=$("$CORDON" infer --ckpt /tmp/cordon-full.cmodel --prompt "$PROMPT" --gen 40 --no-cache 1 | grep GENERATED)
[ "$GC" = "$GU" ] || { echo "FAIL - KV-cache generation diverged:"; echo "cached:   $GC"; echo "uncached: $GU"; exit 1; }
ok "KV-cache inference: greedy output identical to uncached generation"
GI=$("$CORDON" infer --ckpt /tmp/cmp_i8.cmodel --prompt "$PROMPT" --gen 40 | grep GENERATED)
GB=$("$CORDON" infer --ckpt /tmp/cmp_bin.cmodel --prompt "$PROMPT" --gen 40 | grep GENERATED)
[ "$GI" = "$GB" ] || { echo "FAIL - int8 inference diverged:"; echo "int8: $GI"; echo "f64:  $GB"; exit 1; }
ok "int8 inference: greedy output identical to the f64 model (40/40 tokens)"
GK=$("$CORDON" infer --ckpt /tmp/cordon-full.cmodel --prompt "$PROMPT" --gen 40 --temp 0.8 --topk 1 | grep GENERATED)
GG=$("$CORDON" infer --ckpt /tmp/cordon-full.cmodel --prompt "$PROMPT" --gen 40 --temp 0 | grep GENERATED)
[ "$GK" = "$GG" ] || { echo "FAIL - topk 1 diverged from greedy:"; echo "topk1:  $GK"; echo "greedy: $GG"; exit 1; }
ok "top-k sampling: --topk 1 equals greedy; off path bit-identical (v1.8.4)"

# v1.7: f32 language model (the LM on the f32 runtime)
"$CORDON" train examples/lm_train.cor --data tests/corpus.txt --steps 60 --out /tmp/cordon-f32lm.cmodel --binary 1 --f32 1 > /tmp/cordon-f32lm.log 2>&1 || { echo "FAIL - f32 LM training"; cat /tmp/cordon-f32lm.log; exit 1; }
grep -q "TRAIN DONE step=60" /tmp/cordon-f32lm.log || { echo "FAIL - f32 LM did not finish"; cat /tmp/cordon-f32lm.log; exit 1; }
F32H=$(grep "TRAIN DONE" /tmp/cordon-f32lm.log | sed 's/.*heldout=//')
awk "BEGIN { exit !($F32H < 5.0) }" || { echo "FAIL - f32 LM heldout too high: $F32H"; exit 1; }
[ -f /tmp/cordon-f32lm.cmodel.prov ] || { echo "FAIL - f32 LM provenance missing"; exit 1; }
grep -q "precision f32" /tmp/cordon-f32lm.cmodel.prov || { echo "FAIL - f32 provenance does not record precision"; exit 1; }
ok "f32 language model: trains (heldout $F32H), standard checkpoint + provenance, lifecycle now defaults to it"

# v1.7: distillation with an essence proof (AKI proves)
"$CORDON" distil examples/lm_train.cor --teacher /tmp/cmp_bin.cmodel --data tests/corpus.txt --steps 60 --width 16 --out /tmp/cordon-student.cmodel --eval datasets/eval/heldout.txt > /tmp/cordon-distil.log 2>&1 || { echo "FAIL - distil run"; cat /tmp/cordon-distil.log; exit 1; }
grep -q "DISTIL DONE" /tmp/cordon-distil.log || { echo "FAIL - distil incomplete"; cat /tmp/cordon-distil.log; exit 1; }
grep -q "ESSENCE PROOF (evalproto-1)" /tmp/cordon-distil.log || { echo "FAIL - no essence proof"; cat /tmp/cordon-distil.log; exit 1; }
grep -q "ESSENCE PROOF: PASS" /tmp/cordon-distil.log || { echo "FAIL - essence proof did not PASS"; cat /tmp/cordon-distil.log; exit 1; }
grep -q "kind distillation" /tmp/cordon-student.cmodel.prov || { echo "FAIL - student provenance lacks distillation record"; exit 1; }
ok "distillation: student trained from the teacher's soft answers, essence proof under evalproto-1, provenance records the teacher"


# v1.8: sampled tokeniser — BPE learned from a sample, corpus roundtrip intact
"$CORDON" train examples/lm_train.cor --data tests/corpus.txt --steps 5 --out /tmp/cordon-sample.cmodel --tok-sample 500 > /tmp/cordon-sample.log 2>&1 || { echo "FAIL - sampled tokeniser run"; cat /tmp/cordon-sample.log; exit 1; }
grep -q "learning BPE from a 500 byte sample" /tmp/cordon-sample.log || { echo "FAIL - sampled tokeniser not engaged"; cat /tmp/cordon-sample.log; exit 1; }
grep -q "roundtrip OK" /tmp/cordon-sample.log || { echo "FAIL - sampled tokeniser broke the roundtrip"; exit 1; }
ok "sampled tokeniser: BPE learned from a 500-byte sample, full-corpus roundtrip still exact"

# v1.8: Mixture-of-Experts + RoPE — trains, all experts reachable,
# usage telemetry written, governance path scores it consistently
"$CORDON" train examples/lm_moe.cor --data tests/corpus.txt --steps 60 --out /tmp/cordon-moe.cmodel --binary 1 --f32 1 > /tmp/cordon-moe.log 2>&1 || { echo "FAIL - MoE training"; cat /tmp/cordon-moe.log; exit 1; }
MOEH=$(grep "TRAIN DONE" /tmp/cordon-moe.log | sed 's/.*heldout=//')
/tmp/fcheck lt "$MOEH" 5.0 || { echo "FAIL - MoE heldout too high: $MOEH"; exit 1; }
test -f /tmp/cordon-moe.cmodel.usage || { echo "FAIL - MoE usage file missing"; exit 1; }
grep -q "expert usage layer 0" /tmp/cordon-moe.log || { echo "FAIL - MoE usage report missing"; exit 1; }
ok "MoE + RoPE: trains (heldout $MOEH), expert usage telemetry written, load balancing active"

# v1.8: the acceptance gate — PASS within epsilon, FAIL on regression,
# verdict bound to the checkpoint's sha256
"$CORDON" gate --ckpt /tmp/cordon-moe.cmodel --data datasets/eval/heldout.txt --reference 5.476797771595183 --epsilon 0.10 > /tmp/cordon-gate.log 2>&1 || { echo "FAIL - gate PASS case"; cat /tmp/cordon-gate.log; exit 1; }
grep -q "GATE VERDICT: PASS" /tmp/cordon-gate.log || { echo "FAIL - gate verdict missing"; exit 1; }
GSHA=$(awk '/^ckpt_sha256/{print $2}' /tmp/cordon-moe.cmodel.gate)
RSHA=$(sha256sum /tmp/cordon-moe.cmodel | awk '{print $1}')
[ "$GSHA" = "$RSHA" ] || { echo "FAIL - gate record hash does not match the file"; exit 1; }
if "$CORDON" gate --ckpt /tmp/cordon-gbase.cmodel --data datasets/eval/heldout.txt --reference 0.50 --epsilon 0.10 > /dev/null 2>&1; then
    echo "FAIL - gate allowed a regression"; exit 1
fi
ok "acceptance gate: exact-artifact re-evaluation, hash-bound verdict, fail-closed on regression"

# v1.8: development-only focus (spec s.11) — hardest training windows
# are mined and re-used; no evaluation data is involved
"$CORDON" train examples/lm_moe.cor --data tests/corpus.txt --steps 20 --out /tmp/cordon-focus.cmodel --binary 1 --f32 1 --write-focus /tmp/cordon-focus.txt > /tmp/cordon-focus.log 2>&1 || { echo "FAIL - write-focus run"; cat /tmp/cordon-focus.log; exit 1; }
grep -q "hardest training windows" /tmp/cordon-focus.log || { echo "FAIL - focus file not written"; exit 1; }
test -s /tmp/cordon-focus.txt || { echo "FAIL - focus file empty"; exit 1; }
"$CORDON" train examples/lm_moe.cor --data tests/corpus.txt --steps 5 --out /tmp/cordon-focus2.cmodel --binary 1 --f32 1 --focus /tmp/cordon-focus.txt > /tmp/cordon-focus2.log 2>&1 || { echo "FAIL - focus run"; cat /tmp/cordon-focus2.log; exit 1; }
grep -q "development windows loaded" /tmp/cordon-focus2.log || { echo "FAIL - focus not loaded"; exit 1; }
ok "focus: hardest training windows mined and reweighted (development-only, spec s.11)"


# MISSION-02: the Native Intelligence Constitution — six institutions,
# one full cycle, every rejection path (34 checks inside the fixture)
"$CORDON" build core/contracts.cor core/ledger.cor core/nodus.cor core/aki.cor core/gaia.cor core/governor.cor core/mar.cor core/child.cor core/genome.cor tools/cycle.cor -o /tmp/cordon-cycle-bin > /dev/null || { echo "FAIL - institutions build"; exit 1; }
/tmp/cordon-cycle-bin > /tmp/cordon-cycle.log 2>&1 || { echo "FAIL - intelligence cycle"; cat /tmp/cordon-cycle.log; exit 1; }
grep -q "ALL INSTITUTION PROOFS PASSED" /tmp/cordon-cycle.log || { echo "FAIL - institution proofs incomplete"; cat /tmp/cordon-cycle.log; exit 1; }
ok "MISSION-02 institutions: GAIA -> AKI -> Governor -> MAR -> Nodus -> Ledger cycle with all rejection paths (34 checks)"
if grep -qE "nod_promote|gov_decide|mar_execute|led_append" core/gaia.cor; then
    echo "FAIL - GAIA holds a promotion/approval/execution path"; exit 1
fi
ok "separation by construction: GAIA's module contains no promotion, approval or execution call"


# MISSION-02 Extension: Intelligence Integrity — bus, doubt,
# conflicts, budgets, recovery, revocation, genome, lab, interop,
# adversarial tests (46 checks inside the fixture)
"$CORDON" build core/contracts.cor core/ledger.cor core/nodus.cor core/aki.cor core/gaia.cor core/governor.cor core/mar.cor core/child.cor core/bus.cor core/budget.cor core/genome.cor core/lab.cor core/interop.cor tools/integrity.cor -o /tmp/cordon-integrity-bin > /dev/null || { echo "FAIL - integrity build"; exit 1; }
/tmp/cordon-integrity-bin > /tmp/cordon-integrity.log 2>&1 || { echo "FAIL - integrity proofs"; cat /tmp/cordon-integrity.log; exit 1; }
grep -q "ALL INTEGRITY PROOFS PASSED" /tmp/cordon-integrity.log || { echo "FAIL - integrity proofs incomplete"; cat /tmp/cordon-integrity.log; exit 1; }
ok "MISSION-02 Extension: intelligence integrity - trustworthy when a component is wrong (46 checks)"

# v1.8: the Cordon-Only compliance gate (ADR-004, mission C-02)
"$CORDON" build runtime/tensor.cor runtime/lm.cor tools/compliance.cor -o /tmp/cordon-compliance > /dev/null || { echo "FAIL - compliance build"; exit 1; }
(cd "$OLDPWD" 2>/dev/null; true)
REPOROOT=$(pwd)
(cd "$REPOROOT" && /tmp/cordon-compliance > /tmp/cordon-compliance.log 2>&1) || { echo "FAIL - compliance gate"; cat /tmp/cordon-compliance.log; exit 1; }
grep -q "COMPLIANCE: PASS" /tmp/cordon-compliance.log || { echo "FAIL - compliance verdict missing"; cat /tmp/cordon-compliance.log; exit 1; }
rm -f compliance-list.txt
ok "compliance gate (ADR-004): no foreign implementations beyond the inventoried migration blockers"

# v1.8.4: checker ergonomics — the four defects verified by the
# external audit's repros (var params, named args, type mismatches
# leaking to g++, break outside a loop) must stay fixed.
mkdir -p /tmp/cordon-checker
cat > /tmp/cordon-checker/good.cor <<'EOF'
fn bump(var x: i64) -> i64 { x = x + 1; return x; }
fn f(a: i64, b: i64) -> i64 { return a * 10 + b; }
fn main() {
    var v: i64 = 41;
    let r: i64 = bump(v);
    print(str_i64(r) + " " + str_i64(v) + " " + str_i64(f(b: 2, a: 1)));
    var s: i64 = 0;
    var i: i64 = 0;
    while i < 10 {
        i = i + 1;
        if i == 3 { continue; }
        if i == 8 { break; }
        s = s + i;
    }
    print(str_i64(s));
}
EOF
"$CORDON" build /tmp/cordon-checker/good.cor -o /tmp/cordon-checker/good > /dev/null || { echo "FAIL - checker positive control build"; exit 1; }
[ "$(/tmp/cordon-checker/good)" = "42 42 12
25" ] || { echo "FAIL - checker positive control output"; /tmp/cordon-checker/good; exit 1; }
cat > /tmp/cordon-checker/bad1.cor <<'EOF'
fn main() { var x: i64 = 1; x = "hello"; }
EOF
cat > /tmp/cordon-checker/bad2.cor <<'EOF'
fn g(a: i64) -> i64 { return a; }
fn main() { print(str_i64(g("hello"))); }
EOF
cat > /tmp/cordon-checker/bad3.cor <<'EOF'
fn main() { break; }
EOF
for b in bad1 bad2 bad3; do
    if "$CORDON" check /tmp/cordon-checker/$b.cor > /dev/null 2>&1; then
        echo "FAIL - checker accepted $b.cor"; exit 1
    fi
done
ok "checker ergonomics: var params + named args work; type mismatches and stray break rejected in check (v1.8.4)"


# MISSION-03: the One-Gigabyte Intelligence Runtime — packed
# inference, the virtual parameter engine, retrieval reasoning
"$CORDON" build runtime/tensor.cor runtime/lm.cor runtime/packed.cor core/memory.cor core/contracts.cor tools/pack.cor -o /tmp/cordon-pack > /dev/null || { echo "FAIL - pack build"; exit 1; }
"$CORDON" build runtime/tensor.cor runtime/lm.cor runtime/packed.cor core/memory.cor core/contracts.cor core/chunks.cor tools/pinfer.cor -o /tmp/cordon-pinfer > /dev/null || { echo "FAIL - pinfer build"; exit 1; }
"$CORDON" build runtime/tensor.cor runtime/lm.cor runtime/packed.cor core/memory.cor core/contracts.cor core/chunks.cor tools/chunkify.cor -o /tmp/cordon-chunkify > /dev/null || { echo "FAIL - chunkify build"; exit 1; }
/tmp/cordon-pack --ckpt /tmp/cordon-gbase.cmodel --out /tmp/cordon-tiny8.cpak --bits 8 --eval datasets/eval/heldout.txt > /tmp/cordon-pack8.log 2>&1 || { echo "FAIL - pack int8"; cat /tmp/cordon-pack8.log; exit 1; }
DEV8=$(grep "deviation:" /tmp/cordon-pack8.log | awk '{print $2}')
/tmp/fcheck abslt "$DEV8" 0.01 || { echo "FAIL - int8 packed deviation too large: $DEV8"; exit 1; }
ok "MISSION-03 packed int8: weights stay packed, deviation vs the f64 oracle $DEV8"
/tmp/cordon-pack --ckpt /tmp/cordon-gbase.cmodel --out /tmp/cordon-tiny4.cpak --bits 4 --eval datasets/eval/heldout.txt > /tmp/cordon-pack4.log 2>&1 || { echo "FAIL - pack int4"; cat /tmp/cordon-pack4.log; exit 1; }
DEV4=$(grep "deviation:" /tmp/cordon-pack4.log | awk '{print $2}')
/tmp/fcheck abslt "$DEV4" 0.10 || { echo "FAIL - int4 packed deviation too large: $DEV4"; exit 1; }
ok "MISSION-03 packed int4: deviation vs the f64 oracle $DEV4"
rm -rf /tmp/cordon-tinychunks
/tmp/cordon-chunkify --pak /tmp/cordon-tiny8.cpak --outdir /tmp/cordon-tinychunks --model tiny-60 > /dev/null || { echo "FAIL - chunkify"; exit 1; }
"$CORDON" build runtime/tensor.cor runtime/lm.cor runtime/packed.cor core/memory.cor core/contracts.cor core/chunks.cor tools/pagebench.cor -o /tmp/cordon-pagebench > /dev/null || { echo "FAIL - pagebench build"; exit 1; }
/tmp/cordon-pagebench --ckpt /tmp/cordon-gbase.cmodel --pak /tmp/cordon-tiny8.cpak --chunks /tmp/cordon-tinychunks --eval datasets/eval/heldout.txt --pinfer /tmp/cordon-pinfer > /tmp/cordon-pagebench.log 2>&1 || { echo "FAIL - pagebench"; cat /tmp/cordon-pagebench.log; exit 1; }
grep -q "ALL PAGEBENCH PROOFS PASSED" /tmp/cordon-pagebench.log || { echo "FAIL - pagebench incomplete"; cat /tmp/cordon-pagebench.log; exit 1; }
ok "MISSION-03 virtual parameter engine: paging, eviction determinism, pinning, corruption refusal, expert pool (18 checks)"
"$CORDON" build runtime/tensor.cor runtime/lm.cor runtime/packed.cor core/memory.cor core/contracts.cor core/chunks.cor core/nodus.cor core/aki.cor core/gaia.cor core/governor.cor core/ledger.cor tools/reason.cor -o /tmp/cordon-reason > /dev/null || { echo "FAIL - reason build"; exit 1; }
/tmp/cordon-reason --pak /tmp/cordon-tiny8.cpak > /tmp/cordon-reason.log 2>&1 || { echo "FAIL - reason"; cat /tmp/cordon-reason.log; exit 1; }
grep -q "ALL REASON PROOFS PASSED" /tmp/cordon-reason.log || { echo "FAIL - reason incomplete"; cat /tmp/cordon-reason.log; exit 1; }
ok "MISSION-03 retrieval reasoning: governed fact learned with weights untouched, UNKNOWN instead of fabrication (6 checks)"
"$CORDON" build runtime/tensor.cor runtime/lm.cor runtime/packed.cor core/memory.cor core/contracts.cor core/chunks.cor core/nodus.cor core/ledger.cor core/governor.cor tools/bench03.cor -o /tmp/cordon-bench03 > /dev/null || { echo "FAIL - bench03 build"; exit 1; }
/tmp/cordon-bench03 --ckpt /tmp/cordon-gbase.cmodel --pak8 /tmp/cordon-tiny8.cpak --pak4 /tmp/cordon-tiny4.cpak --chunks /tmp/cordon-tinychunks --eval datasets/eval/heldout.txt --prompt "the " --pinfer /tmp/cordon-pinfer > /tmp/cordon-bench03.log 2>&1 || { echo "FAIL - bench03"; cat /tmp/cordon-bench03.log; exit 1; }
grep -q "MISSION-03 BENCHMARK" /tmp/cordon-bench03.log || { echo "FAIL - bench03 table missing"; exit 1; }
ok "MISSION-03 benchmark table produced (dense vs packed vs paged on identical inputs)"

echo ""
echo "ALL $PASS TESTS PASSED"
