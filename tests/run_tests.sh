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
for f in examples/hello.cor examples/numeric_kernel.cor examples/tiny_lm.cor examples/tensor_kernel.cor examples/lm_train.cor examples/lm_tied.cor examples/lm_medium.cor examples/lifecycle_medium.cor; do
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
check_bad "mutating a let array" 'fn main() { let a: Array<i64> = [1, 2]; a[0] = 3; }' "immutable let array"
check_bad "push onto a let array" 'fn main() { let a: Array<i64> = [1]; push(a, 2); }' "immutable let array"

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
"$CORDON" train examples/lm_train.cor --data tests/corpus.txt --steps 0 --out /tmp/cordon-gbase.cmodel > /dev/null 2>&1 || { echo "FAIL - govern base training"; exit 1; }
# REDESIGNED (coverage pass): the pair used to be base=60 steps vs
# candidate=20 steps, and promotion only passed because MORE training
# on the tiny corpus scores WORSE on the frozen corpus (5.075 at 20
# steps vs 5.477 at 60) — a property of this corpus's overfitting
# curve, not of the gate; any change to corpus, schedule or model
# could silently invert it. The pair is now base = UNTRAINED (0 steps,
# frozen loss 6.406) vs candidate = 60 steps (5.477): the ordering
# rests on the structural fact that a model trained on English prose
# beats an untrained one on held-out English prose (margin ~0.93,
# more than twice the old inversion margin ~0.40). What the test
# proves is unchanged: the gate's decision logic over the signed
# chain — promote on a real improvement, refuse regressions, byte
# swaps, unsigned baselines and provenance-less candidates.
"$CORDON" train examples/lm_train.cor --data tests/corpus.txt --steps 60 --out /tmp/cordon-gcand.cmodel > /dev/null 2>&1 || { echo "FAIL - govern candidate training"; exit 1; }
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

# genqual isolation: the frozen battery prompts are refused as
# training data on every corpus-consuming entry point (train f64,
# train --f32, distil — lifecycle delegates to the train drivers).
# The boundary is exact, mirroring the eval-corpus scan: a verbatim
# prompt embedded in other text refuses; the same corpus with the
# prompt removed trains; a one-word near-miss trains.
printf 'the river runs cold and the wind blows over the hills. people in the village tell stories by the fire. John has three apples. He gives one apple to Mary. John now has two apples in his basket. the seasons turn and the village goes on with its days.\n' > /tmp/cordon-gq-bad.txt
if "$CORDON" train examples/lm_train.cor --data /tmp/cordon-gq-bad.txt --steps 5 --out /tmp/cordon-gq.cmodel 2> /tmp/cordon-gq.err; then
    echo "FAIL - training on a corpus containing a genqual-1 prompt was allowed"; exit 1
fi
grep -q "GENQUAL ISOLATION VIOLATION" /tmp/cordon-gq.err || { echo "FAIL - genqual isolation message missing"; cat /tmp/cordon-gq.err; exit 1; }
grep -q "genqual-1 #1" /tmp/cordon-gq.err || { echo "FAIL - genqual refusal did not name the prompt"; cat /tmp/cordon-gq.err; exit 1; }
ok "genqual isolation: train refuses a corpus containing a genqual-1 prompt"
if "$CORDON" train examples/lm_train.cor --data /tmp/cordon-gq-bad.txt --steps 5 --f32 1 --out /tmp/cordon-gq.cmodel 2> /tmp/cordon-gq32.err; then
    echo "FAIL - f32 training on a genqual-contaminated corpus was allowed"; exit 1
fi
grep -q "GENQUAL ISOLATION VIOLATION" /tmp/cordon-gq32.err || { echo "FAIL - genqual f32 isolation message missing"; cat /tmp/cordon-gq32.err; exit 1; }
ok "genqual isolation: train --f32 refuses the same corpus"
printf 'words about numbers and sums. Four plus five equals nine, and that is a fact worth learning. more words follow here to fill the page with ordinary text.\n' > /tmp/cordon-gq-bad2.txt
if "$CORDON" distil examples/lm_train.cor --teacher /tmp/cordon-no-teacher.cmodel --data /tmp/cordon-gq-bad2.txt --steps 5 --out /tmp/cordon-gq-student.cmodel 2> /tmp/cordon-gq-distil.err; then
    echo "FAIL - distil on a corpus containing a genqual-2 prompt was allowed"; exit 1
fi
grep -q "GENQUAL ISOLATION VIOLATION" /tmp/cordon-gq-distil.err || { echo "FAIL - genqual distil isolation message missing"; cat /tmp/cordon-gq-distil.err; exit 1; }
grep -q "genqual-2 #9" /tmp/cordon-gq-distil.err || { echo "FAIL - genqual distil refusal did not name the prompt"; cat /tmp/cordon-gq-distil.err; exit 1; }
ok "genqual isolation: distil refuses a corpus containing a genqual-2 prompt (refusal precedes teacher load)"
printf 'the river runs cold and the wind blows over the hills. people in the village tell stories by the fire. the seasons turn and the village goes on with its days, and the days are long and full of small work.\n' > /tmp/cordon-gq-clean.txt
"$CORDON" train examples/lm_train.cor --data /tmp/cordon-gq-clean.txt --steps 5 --out /tmp/cordon-gq-ok.cmodel > /dev/null 2>&1 || { echo "FAIL - clean corpus (prompt removed) was refused"; exit 1; }
ok "genqual isolation: the same corpus with the prompt removed trains"
printf 'the river runs cold and the wind blows over the hills. people in the village tell stories by the fire. John has four apples. He gives one apple to Mary. John now has two apples in his basket. the seasons turn and the village goes on with its days.\n' > /tmp/cordon-gq-near.txt
"$CORDON" train examples/lm_train.cor --data /tmp/cordon-gq-near.txt --steps 5 --out /tmp/cordon-gq-near.cmodel > /dev/null 2>&1 || { echo "FAIL - near-miss corpus (one word changed) was refused"; exit 1; }
ok "genqual isolation: a one-word near-miss trains (the boundary is exact)"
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

# f32/f64 cross-runtime parity: the SAME declaration, data, seed and
# step count through both runtimes must land at nearly the same
# frozen-corpus loss. /tmp/cmp_bin.cmodel (compression section above)
# is the identical f64 run — 60 steps, --binary 1 — so no extra
# training is needed. Measured on the frozen corpus with the govern
# evaluator: f64 5.4768 vs f32 5.3953, |diff| = 0.0815. Tolerance 0.25
# (~3x headroom): far tighter than the ~0.93 gap to the untrained
# model, and the bug class this guards (v1.7's t32sum_axis1 shape
# error) produced losses that were visibly wrong, not marginal.
P64=$("$GOV" evaluate --ckpt /tmp/cmp_bin.cmodel --data datasets/eval/heldout.txt | awk 'NR==1 {print $2}')
P32=$("$GOV" evaluate --ckpt /tmp/cordon-f32lm.cmodel --data datasets/eval/heldout.txt | awk 'NR==1 {print $2}')
awk "BEGIN { d = $P64 - $P32; if (d < 0) d = -d; exit !(d < 0.25) }" || { echo "FAIL - f32/f64 parity: f64 $P64 vs f32 $P32"; exit 1; }
ok "f32/f64 cross-runtime parity: identical training agrees within 0.25 on the frozen corpus (f64 $P64, f32 $P32)"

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

# Language Programme Phase A: the Cordon crypto library proofs —
# SHA-512 (FIPS 180-4 vectors + byte-array differential against the
# reference implementation) and Ed25519 (RFC 8032 vectors +
# differential fixtures), the runtime features the Seal port
# stands on (runtime/sha512.cor, runtime/ed25519.cor).
"$CORDON" build runtime/sha512.cor tests/sha512_proofs.cor -o /tmp/cordon-sha512-proofs > /dev/null || { echo "FAIL - sha512 proofs build"; exit 1; }
/tmp/cordon-sha512-proofs > /tmp/cordon-sha512.log 2>&1 || { echo "FAIL - sha512 proofs"; cat /tmp/cordon-sha512.log; exit 1; }
grep -q "SHA512: ALL VECTORS PASS" /tmp/cordon-sha512.log || { echo "FAIL - sha512 proofs incomplete"; cat /tmp/cordon-sha512.log; exit 1; }
ok "crypto library: SHA-512 (FIPS vectors + differential byte-array vectors)"
"$CORDON" build runtime/sha512.cor runtime/ed25519.cor tests/ed25519_proofs.cor -o /tmp/cordon-ed25519-proofs > /dev/null || { echo "FAIL - ed25519 proofs build"; exit 1; }
/tmp/cordon-ed25519-proofs > /tmp/cordon-ed25519.log 2>&1 || { echo "FAIL - ed25519 proofs"; cat /tmp/cordon-ed25519.log; exit 1; }
grep -q "ED25519: ALL VECTORS PASS" /tmp/cordon-ed25519.log || { echo "FAIL - ed25519 proofs incomplete"; cat /tmp/cordon-ed25519.log; exit 1; }
ok "crypto library: Ed25519 sign/verify (RFC 8032 + differential fixtures)"
# The independent review battery is the standing acceptance test
# for STRICT verification semantics (docs/v1/ED25519-REVIEW.md,
# docs/v1/ED25519-SEMANTICS-DECISION.md): 27 verify cases against
# a strict reference (canonical encodings + small-order screening
# enforced) must run divergence-free, and the 117 arithmetic
# differentials must stay green. Exit 0 is required, so the
# semantics cannot silently widen again.
"$CORDON" build runtime/sha512.cor runtime/ed25519.cor tests/ed25519_review_battery.cor -o /tmp/cordon-ed25519-battery > /dev/null || { echo "FAIL - ed25519 review battery build"; exit 1; }
/tmp/cordon-ed25519-battery > /tmp/cordon-ed25519-battery.log 2>&1 || { echo "FAIL - ed25519 review battery"; cat /tmp/cordon-ed25519-battery.log; exit 1; }
grep -q "REVIEW-BATTERY: CLEAN" /tmp/cordon-ed25519-battery.log || { echo "FAIL - ed25519 review battery incomplete"; cat /tmp/cordon-ed25519-battery.log; exit 1; }
ok "crypto library: Ed25519 strict-semantics review battery (27 verify cases, divergence-free + 117 arithmetic differentials)"
"$CORDON" build runtime/sha512.cor runtime/ed25519.cor runtime/json.cor runtime/base64.cor tests/json_proofs.cor -o /tmp/cordon-json-proofs > /dev/null || { echo "FAIL - json proofs build"; exit 1; }
/tmp/cordon-json-proofs tools/seal > /tmp/cordon-json.log 2>&1 || { echo "FAIL - json proofs"; cat /tmp/cordon-json.log; exit 1; }
grep -q "JSON: ALL CHECKS PASS" /tmp/cordon-json.log || { echo "FAIL - json proofs incomplete"; cat /tmp/cordon-json.log; exit 1; }
ok "data library: JSON parse/canonical/pretty + Base64 (real Seal artefacts verified end to end)"

# Language Programme Phase C runtime features: Unix-domain sockets,
# socket peer identity and the wall-clock epoch builtin. The relays
# in deploy/ and the public Pandora proxy stand on these primitives;
# the proof is self-contained on loopback and /tmp sockets.
"$CORDON" build tests/net_runtime_proofs.cor -o /tmp/cordon-net-runtime-proofs > /dev/null || { echo "FAIL - net runtime proofs build"; exit 1; }
/tmp/cordon-net-runtime-proofs > /tmp/cordon-net-runtime.log 2>&1 || { echo "FAIL - net runtime proofs"; cat /tmp/cordon-net-runtime.log; exit 1; }
grep -q "NET_RUNTIME_PROOFS PASS" /tmp/cordon-net-runtime.log || { echo "FAIL - net runtime proofs incomplete"; cat /tmp/cordon-net-runtime.log; exit 1; }
ok "runtime networking: Unix sockets (0600), peer identity and wall-clock epoch proofs"

# Language Programme Phase D runtime feature: zlib compression
# (the Pandora Compress pack toolchain stands on it). The
# builtins call the same libz entry points CPython's zlib module
# wraps; byte-identity is proven against recorded CPython
# vectors, and the fixpoint above proves the compiler change
# self-hosts.
"$CORDON" build tests/zlib_runtime_proofs.cor -o /tmp/cordon-zlib-runtime-proofs > /dev/null || { echo "FAIL - zlib runtime proofs build"; exit 1; }
/tmp/cordon-zlib-runtime-proofs > /tmp/cordon-zlib-runtime.log 2>&1 || { echo "FAIL - zlib runtime proofs"; cat /tmp/cordon-zlib-runtime.log; exit 1; }
grep -q "ZLIB_RUNTIME_PROOFS PASS" /tmp/cordon-zlib-runtime.log || { echo "FAIL - zlib runtime proofs incomplete"; cat /tmp/cordon-zlib-runtime.log; exit 1; }
ok "runtime compression: zlib compress/decompress byte-identical to CPython zlib (recorded vectors)"

# Eclipse port runtime features: dictionary zlib (memLevel 9,
# preset dictionary) and lzma. The builtins call the same libz /
# liblzma entry points CPython wraps; byte-identity is proven
# against recorded CPython vectors, and the fixpoint above proves
# the compiler change self-hosts.
"$CORDON" build tests/eclipse_runtime_proofs.cor -o /tmp/cordon-eclipse-runtime-proofs > /dev/null || { echo "FAIL - eclipse runtime proofs build"; exit 1; }
/tmp/cordon-eclipse-runtime-proofs > /tmp/cordon-eclipse-runtime.log 2>&1 || { echo "FAIL - eclipse runtime proofs"; cat /tmp/cordon-eclipse-runtime.log; exit 1; }
grep -q "ECLIPSE_RUNTIME_PROOFS PASS" /tmp/cordon-eclipse-runtime.log || { echo "FAIL - eclipse runtime proofs incomplete"; cat /tmp/cordon-eclipse-runtime.log; exit 1; }
ok "runtime compression: dictionary zlib + lzma byte-identical to CPython (recorded vectors)"

# Phase 0 enforcement (LANGUAGE-PROGRAMME.md): no NEW foreign files
# beyond the enforcement baseline — the suite-level fence behind the
# commit-time hook (tools/enforcement/hooks/pre-commit). Fires in
# any clone, hooks or no hooks.
"$CORDON" build runtime/tensor.cor runtime/lm.cor tools/enforcement/foreign_gate.cor -o /tmp/cordon-foreign-gate > /dev/null || { echo "FAIL - foreign-gate build"; exit 1; }
FGROOT=$(pwd)
(cd "$FGROOT" && /tmp/cordon-foreign-gate tree > /tmp/cordon-foreign-gate.log 2>&1) || { echo "FAIL - new foreign file (Phase 0 enforcement)"; cat /tmp/cordon-foreign-gate.log; exit 1; }
grep -q "FOREIGN-GATE: PASS" /tmp/cordon-foreign-gate.log || { echo "FAIL - foreign-gate verdict missing"; cat /tmp/cordon-foreign-gate.log; exit 1; }
rm -f build/foreign-gate-list.txt
ok "Phase 0 enforcement: no new foreign files beyond the enforcement baseline"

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

# --- coverage pass: the shipped tools the suite never invoked --------
# Twelve shipped tools had ZERO suite references. Each test below is a
# smoke run plus at least one behavioural assertion, on fixtures whose
# expected outputs were measured against the tools themselves.

# dataset: Gutenberg preparation. The expected bytes pin the tool's
# real cleaning semantics exactly: header/footer cut at the markers,
# CR becomes LF (so each CRLF pair yields a blank line, runs capped at
# two), tab becomes space, non-ASCII bytes dropped. The shipped
# corpora in datasets/prepared/ are double-spaced the same way — these
# ARE the semantics the pipeline runs on.
"$CORDON" build runtime/tensor.cor runtime/lm.cor tools/dataset.cor -o /tmp/cordon-dataset > /dev/null || { echo "FAIL - dataset build"; exit 1; }
printf 'Header junk line\r\n*** START OF THE PROJECT GUTENBERG EBOOK FIXTURE ***\r\nFirst line of the book.\r\nA line\twith a tab and caf\303\251 bytes.\r\n\r\n\r\n\r\nLast line of the book.\r\n*** END OF THE PROJECT GUTENBERG EBOOK FIXTURE ***\r\nFooter junk line\r\n' > /tmp/cordon-ds-raw.txt
printf 'First line of the book.\n\nA line with a tab and caf bytes.\n\nLast line of the book.\n\n' > /tmp/cordon-ds-expected.txt
/tmp/cordon-dataset --in /tmp/cordon-ds-raw.txt --out /tmp/cordon-ds-out.txt > /dev/null || { echo "FAIL - dataset run"; exit 1; }
cmp -s /tmp/cordon-ds-expected.txt /tmp/cordon-ds-out.txt || { echo "FAIL - dataset cleaning semantics changed"; diff /tmp/cordon-ds-expected.txt /tmp/cordon-ds-out.txt; exit 1; }
ok "dataset tool: Gutenberg cut + cleaning rules produce the exact expected bytes"

# curriculum: the generator is fixed-seed, so its output must remain
# byte-identical to the shipped corpus, and its built-in exclusion
# self-check (no genqual battery fragments) must pass.
"$CORDON" build runtime/tensor.cor runtime/lm.cor tools/curriculum.cor -o /tmp/cordon-curriculum > /dev/null || { echo "FAIL - curriculum build"; exit 1; }
/tmp/cordon-curriculum --out /tmp/cordon-curriculum-regen.txt > /tmp/cordon-curriculum.log 2>&1 || { echo "FAIL - curriculum run"; cat /tmp/cordon-curriculum.log; exit 1; }
grep -q "CURRICULUM EXCLUSION CHECK: PASS" /tmp/cordon-curriculum.log || { echo "FAIL - curriculum exclusion check"; cat /tmp/cordon-curriculum.log; exit 1; }
cmp -s /tmp/cordon-curriculum-regen.txt datasets/prepared/curriculum.txt || { echo "FAIL - curriculum output no longer byte-identical to the shipped corpus"; exit 1; }
ok "curriculum tool: regenerated corpus is byte-identical to the shipped one, exclusion check passes"

# atoms: Webster's fixture — 3 terms, 4 definition atoms, one synonym
# link resolved (synonyms are links, never merges).
"$CORDON" build runtime/tensor.cor runtime/lm.cor tools/atoms.cor -o /tmp/cordon-atoms > /dev/null || { echo "FAIL - atoms build"; exit 1; }
cat > /tmp/cordon-websters.txt <<'EOF'
APPLE
Ap"ple, n.
Defn: The round fruit of the apple tree, with red or green skin and crisp flesh.
Defn: The tree itself, widely grown in orchards for its fruit.

BANANA
Ba*na"na, n.
Defn: A long curved fruit with a yellow skin and soft sweet flesh.

ORANGE
Or"ange, n.
Defn: A round citrus fruit with a tough orange rind and juicy segments.
Syn. -- Apple.
EOF
/tmp/cordon-atoms extract --dict /tmp/cordon-websters.txt --out /tmp/cordon-atoms.txt --card /tmp/cordon-atoms.card > /dev/null || { echo "FAIL - atoms extract"; exit 1; }
grep -q "^terms 3$" /tmp/cordon-atoms.card || { echo "FAIL - atoms term count"; cat /tmp/cordon-atoms.card; exit 1; }
grep -q "^atoms 4$" /tmp/cordon-atoms.card || { echo "FAIL - atoms atom count"; cat /tmp/cordon-atoms.card; exit 1; }
grep -q "^links_resolved 1$" /tmp/cordon-atoms.card || { echo "FAIL - atoms synonym link not resolved"; cat /tmp/cordon-atoms.card; exit 1; }
[ "$(grep -c '^ATOM|' /tmp/cordon-atoms.txt)" = "4" ] || { echo "FAIL - atoms store line count"; exit 1; }
grep -q "concept=apple" /tmp/cordon-atoms.txt || { echo "FAIL - atoms store missing apple"; exit 1; }
ok "atoms tool: 3 terms -> 4 atoms, synonym link resolved, store well-formed"
/tmp/cordon-atoms discharge --atoms /tmp/cordon-atoms.txt --n 6 --out /tmp/cordon-discharge.txt > /dev/null || { echo "FAIL - atoms discharge"; exit 1; }
[ "$(wc -l < /tmp/cordon-discharge.txt)" = "6" ] || { echo "FAIL - discharge line count"; exit 1; }
grep -qi "apple" /tmp/cordon-discharge.txt || { echo "FAIL - discharge content"; exit 1; }
ok "atoms discharge: exactly 6 training lines sampled from the store"

# cap v1: the lossless pack must verify and round-trip byte-identically.
"$CORDON" build runtime/tensor.cor runtime/lm.cor tools/cap.cor -o /tmp/cordon-cap > /dev/null || { echo "FAIL - cap build"; exit 1; }
/tmp/cordon-cap verify --in /tmp/cordon-atoms.txt > /tmp/cordon-cap.log 2>&1 || { echo "FAIL - cap verify"; cat /tmp/cordon-cap.log; exit 1; }
grep -q "LOSSLESS: PASS" /tmp/cordon-cap.log || { echo "FAIL - cap not lossless"; cat /tmp/cordon-cap.log; exit 1; }
/tmp/cordon-cap pack --in /tmp/cordon-atoms.txt --out /tmp/cordon-atoms.cap > /dev/null || { echo "FAIL - cap pack"; exit 1; }
/tmp/cordon-cap unpack --in /tmp/cordon-atoms.cap --out /tmp/cordon-atoms-back.txt > /dev/null || { echo "FAIL - cap unpack"; exit 1; }
cmp -s /tmp/cordon-atoms.txt /tmp/cordon-atoms-back.txt || { echo "FAIL - cap round trip differs"; exit 1; }
ok "CAP v1: verify lossless, pack/unpack round trip byte-identical"

# cap2: the frozen baseline format — verify, hash agreement with the
# store, per-concept lookup (hit and miss), and the bench harness.
"$CORDON" build runtime/tensor.cor runtime/lm.cor tools/cap2.cor -o /tmp/cordon-cap2 > /dev/null || { echo "FAIL - cap2 build"; exit 1; }
/tmp/cordon-cap2 verify --in /tmp/cordon-atoms.txt > /tmp/cordon-cap2.log 2>&1 || { echo "FAIL - cap2 verify"; cat /tmp/cordon-cap2.log; exit 1; }
grep -q "LOSSLESS: PASS" /tmp/cordon-cap2.log || { echo "FAIL - cap2 not lossless"; cat /tmp/cordon-cap2.log; exit 1; }
CAPSHA=$(grep "sha256:" /tmp/cordon-cap2.log | awk '{print $2}')
STORESHA=$(sha256sum /tmp/cordon-atoms.txt | awk '{print $1}')
[ "$CAPSHA" = "$STORESHA" ] || { echo "FAIL - cap2 sha does not match the store"; exit 1; }
/tmp/cordon-cap2 pack --in /tmp/cordon-atoms.txt --out /tmp/cordon-atoms.cap2 > /dev/null || { echo "FAIL - cap2 pack"; exit 1; }
/tmp/cordon-cap2 get --in /tmp/cordon-atoms.cap2 --concept apple > /tmp/cordon-cap2-get.log 2>&1 || { echo "FAIL - cap2 get apple"; exit 1; }
grep -q "CAP2 GET: 2 atom(s) for 'apple'" /tmp/cordon-cap2-get.log || { echo "FAIL - cap2 get apple result"; cat /tmp/cordon-cap2-get.log; exit 1; }
/tmp/cordon-cap2 get --in /tmp/cordon-atoms.cap2 --concept kumquat > /tmp/cordon-cap2-miss.log 2>&1 || { echo "FAIL - cap2 get kumquat"; exit 1; }
grep -q "no atoms for concept 'kumquat'" /tmp/cordon-cap2-miss.log || { echo "FAIL - cap2 get miss result"; cat /tmp/cordon-cap2-miss.log; exit 1; }
/tmp/cordon-cap2 bench --in /tmp/cordon-atoms.cap2 --n 20 > /tmp/cordon-cap2-bench.log 2>&1 || { echo "FAIL - cap2 bench"; exit 1; }
grep -q "CAP2 BENCH" /tmp/cordon-cap2-bench.log || { echo "FAIL - cap2 bench output"; exit 1; }
ok "CAP v2: verify lossless + hash-bound, concept lookup hits and misses, bench runs"

# battery: analyse must report the corpus's true byte count; condense
# manifests must tell the truth (source hash, battery size). Selection
# is passage-granular (20 unique lines), so the size contract is
# structural: fill to the target, overshoot by less than one passage.
"$CORDON" build runtime/tensor.cor runtime/lm.cor tools/battery.cor -o /tmp/cordon-battery > /dev/null || { echo "FAIL - battery build"; exit 1; }
/tmp/cordon-battery analyse --in tests/corpus.txt > /tmp/cordon-battery.log 2>&1 || { echo "FAIL - battery analyse"; exit 1; }
grep -q "CBC ANALYSE" /tmp/cordon-battery.log || { echo "FAIL - battery analyse output"; exit 1; }
ANBYTES=$(awk '/^  bytes:/{print $2}' /tmp/cordon-battery.log)
[ "$ANBYTES" = "$(stat -c %s tests/corpus.txt)" ] || { echo "FAIL - battery analyse byte count: $ANBYTES"; exit 1; }
ok "battery analyse: header + true byte count of the corpus"
/tmp/cordon-battery condense --in tests/corpus.txt --target 3000 --out /tmp/cordon-battery.txt --manifest /tmp/cordon-battery.manifest > /dev/null || { echo "FAIL - battery condense"; exit 1; }
grep -q "^cbc-battery v2$" /tmp/cordon-battery.manifest || { echo "FAIL - battery manifest header"; exit 1; }
MSHA=$(awk '/^source_sha256/{print $2}' /tmp/cordon-battery.manifest)
[ "$MSHA" = "$(sha256sum tests/corpus.txt | awk '{print $1}')" ] || { echo "FAIL - battery manifest source hash"; exit 1; }
MBYTES=$(awk '/^battery_bytes/{print $2}' /tmp/cordon-battery.manifest)
[ "$MBYTES" = "$(stat -c %s /tmp/cordon-battery.txt)" ] || { echo "FAIL - battery manifest size disagrees with the file"; exit 1; }
ok "battery condense: manifest is truthful (format, source hash, battery size)"
/tmp/cordon-battery condense --in datasets/prepared/curriculum.txt --target 20000 --out /tmp/cordon-battery-curr.txt --manifest /tmp/cordon-battery-curr.manifest > /dev/null || { echo "FAIL - battery condense curriculum"; exit 1; }
CBYTES=$(awk '/^battery_bytes/{print $2}' /tmp/cordon-battery-curr.manifest)
[ "$CBYTES" = "$(stat -c %s /tmp/cordon-battery-curr.txt)" ] || { echo "FAIL - curriculum battery manifest size"; exit 1; }
awk "BEGIN { exit !($CBYTES >= 20000 && $CBYTES <= 22000) }" || { echo "FAIL - battery selection out of contract: $CBYTES for target 20000 (measured 21271)"; exit 1; }
KEPT=$(awk '/^passages_kept/{print $2}' /tmp/cordon-battery-curr.manifest)
TOTALP=$(awk '/^passages_kept/{print $4}' /tmp/cordon-battery-curr.manifest)
[ "$KEPT" -lt "$TOTALP" ] || { echo "FAIL - battery kept every passage ($KEPT of $TOTALP)"; exit 1; }
ok "battery condense: selection fills to the target within one passage ($CBYTES bytes, $KEPT of $TOTALP passages)"

# probe: factual-line membership — kept and dropped pools must be
# built correctly, and the exposure counter must agree with reality.
"$CORDON" build runtime/tensor.cor runtime/lm.cor tools/probe.cor -o /tmp/cordon-probe > /dev/null || { echo "FAIL - probe build"; exit 1; }
cat > /tmp/cordon-probe-lib.txt <<'EOF'
The river at Milltown rose 4 feet during the spring flood of 1892.
A quiet line of prose without any numbers in it at all, just words.
The railway reached the valley in 1871 and changed the town forever.
EOF
printf 'The river at Milltown rose 4 feet during the spring flood of 1892.\n' > /tmp/cordon-probe-battery.txt
/tmp/cordon-probe --lib /tmp/cordon-probe-lib.txt --battery /tmp/cordon-probe-battery.txt --n 10 --kept /tmp/cordon-probe-kept.txt --dropped /tmp/cordon-probe-dropped.txt > /tmp/cordon-probe.log 2>&1 || { echo "FAIL - probe build run"; cat /tmp/cordon-probe.log; exit 1; }
grep -q "factual kept pool: 1 -> probe 1" /tmp/cordon-probe.log || { echo "FAIL - probe kept pool"; cat /tmp/cordon-probe.log; exit 1; }
grep -q "factual dropped pool: 1 -> probe 1" /tmp/cordon-probe.log || { echo "FAIL - probe dropped pool"; cat /tmp/cordon-probe.log; exit 1; }
grep -q "Milltown" /tmp/cordon-probe-kept.txt || { echo "FAIL - kept probe content"; exit 1; }
grep -q "railway" /tmp/cordon-probe-dropped.txt || { echo "FAIL - dropped probe content"; exit 1; }
/tmp/cordon-probe exposure --probe /tmp/cordon-probe-kept.txt --corpus /tmp/cordon-probe-lib.txt | grep -q "present=1 of 1" || { echo "FAIL - exposure kept"; exit 1; }
/tmp/cordon-probe exposure --probe /tmp/cordon-probe-dropped.txt --corpus /tmp/cordon-probe-battery.txt | grep -q "present=0 of 1" || { echo "FAIL - exposure dropped"; exit 1; }
ok "probe tool: kept/dropped factual pools built correctly, exposure counts agree"

# genquality: the genqual-1 runner against the suite's own 120-step
# checkpoint. The battery total is pinned to a RANGE, not a point:
# the measured total for this checkpoint is 0/16, and the gate's job
# is to catch a broken runner or scorer (a corrupted scorer reporting
# 16/16, a format change, a crash) — not to freeze model quality.
# Range [0,2] leaves room for a lucky token after legitimate numeric
# changes while still tripping on systematic scorer failure.
"$CORDON" build runtime/tensor.cor runtime/lm.cor tools/genquality.cor -o /tmp/cordon-genquality > /dev/null || { echo "FAIL - genquality build"; exit 1; }
/tmp/cordon-genquality --ckpt /tmp/cordon-full.cmodel --vocab-data tests/corpus.txt > /tmp/cordon-genquality.log 2>&1 || { echo "FAIL - genquality run"; cat /tmp/cordon-genquality.log; exit 1; }
grep -q "GENQUALITY (genqual-1)" /tmp/cordon-genquality.log || { echo "FAIL - genquality header"; exit 1; }
grep -Eq "battery: reasoning [0-4]/4, comprehension [0-4]/4, arithmetic [0-4]/4, instruction [0-4]/4" /tmp/cordon-genquality.log || { echo "FAIL - genquality category line"; cat /tmp/cordon-genquality.log; exit 1; }
GTOT=$(sed -n 's/^BATTERY TOTAL: \([0-9]*\)\/16$/\1/p' /tmp/cordon-genquality.log)
[ -n "$GTOT" ] || { echo "FAIL - genquality total line"; cat /tmp/cordon-genquality.log; exit 1; }
awk "BEGIN { exit !($GTOT >= 0 && $GTOT <= 2) }" || { echo "FAIL - genquality total out of pinned range [0,2]: $GTOT (measured 0 for this checkpoint)"; exit 1; }
ok "genquality runner: genqual-1 battery executes, total $GTOT/16 within the pinned range [0,2]"

# tokpack: the token pack must round-trip byte-identically and its
# header must bind the corpus it was packed from.
"$CORDON" build runtime/tensor.cor runtime/lm.cor tools/tokpack.cor -o /tmp/cordon-tokpack > /dev/null || { echo "FAIL - tokpack build"; exit 1; }
/tmp/cordon-tokpack pack --ckpt /tmp/cordon-full.cmodel --in tests/corpus.txt --out /tmp/cordon-corpus.tokp > /tmp/cordon-tokpack.log 2>&1 || { echo "FAIL - tokpack pack"; cat /tmp/cordon-tokpack.log; exit 1; }
grep -q "TOKP tokens" /tmp/cordon-tokpack.log || { echo "FAIL - tokpack pack output"; exit 1; }
/tmp/cordon-tokpack info --in /tmp/cordon-corpus.tokp > /tmp/cordon-tokpack-info.log 2>&1 || { echo "FAIL - tokpack info"; exit 1; }
grep -q "TOKP1" /tmp/cordon-tokpack-info.log || { echo "FAIL - tokpack info header"; exit 1; }
/tmp/cordon-tokpack unpack --ckpt /tmp/cordon-full.cmodel --in /tmp/cordon-corpus.tokp --out /tmp/cordon-corpus-unpacked.txt > /tmp/cordon-tokpack-unpack.log 2>&1 || { echo "FAIL - tokpack unpack"; cat /tmp/cordon-tokpack-unpack.log; exit 1; }
grep -q "ROUNDTRIP: MATCH" /tmp/cordon-tokpack-unpack.log || { echo "FAIL - tokpack roundtrip verdict"; cat /tmp/cordon-tokpack-unpack.log; exit 1; }
cmp -s tests/corpus.txt /tmp/cordon-corpus-unpacked.txt || { echo "FAIL - tokpack roundtrip bytes differ"; exit 1; }
ok "tokpack: pack/info/unpack round trip byte-identical, header verified"

# tokproof: the fast encoder must reproduce the oracle encoder's token
# stream exactly on the eval corpus, the curriculum and a short text.
"$CORDON" build runtime/tensor.cor runtime/lm.cor tools/tokproof.cor -o /tmp/cordon-tokproof > /dev/null || { echo "FAIL - tokproof build"; exit 1; }
/tmp/cordon-tokproof --ckpt /tmp/cordon-full.cmodel > /tmp/cordon-tokproof.log 2>&1 || { echo "FAIL - tokproof run"; cat /tmp/cordon-tokproof.log; exit 1; }
grep -q "TOKPROOF: ALL EQUAL" /tmp/cordon-tokproof.log || { echo "FAIL - tokproof verdict"; cat /tmp/cordon-tokproof.log; exit 1; }
ok "tokproof: fast encoder == oracle encoder on all three corpora"

# learn_forever: the autonomous learner cannot be suite-tested live —
# a real cycle needs the network (Gutenberg), sibling binaries, and on
# success WRITES the production demo slot. So the suite runs one cycle
# in a fully stubbed environment: fake curl (a synthetic book), fake
# sibling tools (instant checkpoints, a fixed evaluator score), and
# cp/mv shadowed by no-ops on PATH, so the real /srv slot can never be
# written. The stub exercises the real state machine — feed, train,
# integrity hash, evaluate — and because publication cannot verify
# against the no-op stubs, the cycle must end in the safety state:
# PUBLISH FAILED, served model untouched, state advanced by one cycle.
"$CORDON" build runtime/tensor.cor runtime/lm.cor tools/learn_forever.cor -o /tmp/cordon-learn > /dev/null || { echo "FAIL - learn_forever build"; exit 1; }
LDIR=$(mktemp -d)
mkdir -p "$LDIR/bin"
printf 'seed pool text for the stub cycle.\n' > "$LDIR/pool.txt"
printf 'stub declaration\n' > "$LDIR/decl.cor"
printf 'stub frozen eval text\n' > "$LDIR/eval.txt"
cat > "$LDIR/bin/curl" <<'EOF'
#!/bin/sh
out=""
while [ $# -gt 0 ]; do if [ "$1" = "-o" ]; then shift; out=$1; fi; shift; done
{ printf 'The Project Gutenberg eBook of Stub\n'; head -c 21000 /dev/zero | tr '\0' 'x'; printf '\n'; } > "$out"
exit 0
EOF
printf '#!/bin/sh\nexit 0\n' > "$LDIR/bin/cp"
printf '#!/bin/sh\nexit 0\n' > "$LDIR/bin/mv"
cat > "$LDIR/dataset" <<'EOF'
#!/bin/sh
out=""
while [ $# -gt 0 ]; do if [ "$1" = "--out" ]; then shift; out=$1; fi; shift; done
printf 'prepared stub book text\n' > "$out"
exit 0
EOF
cat > "$LDIR/cordon" <<'EOF'
#!/bin/sh
out=""
while [ $# -gt 0 ]; do if [ "$1" = "--out" ]; then shift; out=$1; fi; shift; done
printf 'stub checkpoint bytes\n' > "$out"
exit 0
EOF
cat > "$LDIR/govern" <<'EOF'
#!/bin/sh
echo 'heldout 5.000000'
exit 0
EOF
chmod +x "$LDIR/bin/curl" "$LDIR/bin/cp" "$LDIR/bin/mv" "$LDIR/dataset" "$LDIR/cordon" "$LDIR/govern" || { echo "FAIL - learn stub setup"; exit 1; }
( cd "$LDIR" && PATH="$LDIR/bin:$PATH" /tmp/cordon-learn once > learn-run.log 2>&1 ) || { echo "FAIL - learn_forever stub cycle"; cat "$LDIR/learn-run.log"; exit 1; }
grep -q "FEED: gutenberg 84 added" "$LDIR/autonomy.log" || { echo "FAIL - learn FEED stage"; cat "$LDIR/autonomy.log"; exit 1; }
grep -q "INTEGRITY: next.cmodel sha256" "$LDIR/autonomy.log" || { echo "FAIL - learn INTEGRITY stage"; cat "$LDIR/autonomy.log"; exit 1; }
grep -q "PUBLISH FAILED: served model left untouched" "$LDIR/autonomy.log" || { echo "FAIL - learn publish safety state"; cat "$LDIR/autonomy.log"; exit 1; }
grep -q "^cycle 1$" "$LDIR/autonomy-state.txt" || { echo "FAIL - learn state did not advance"; cat "$LDIR/autonomy-state.txt"; exit 1; }
grep -q "autonomy: exit after cycle 1" "$LDIR/autonomy.log" || { echo "FAIL - learn exit line"; cat "$LDIR/autonomy.log"; exit 1; }
rm -rf "$LDIR"
ok "learn_forever: one stubbed cycle runs feed->train->integrity->evaluate and fails safe on publish"

# The two shell runners cannot be executed by the suite: halving-loop
# first waits up to 3h for a checkpoint, then trains for most of a day;
# run-arms cds to a hardcoded absolute tree and trains three 400-step
# arms. A syntax check is the honest gate here — their constituent
# operations (train, distil, gate, genquality) are each covered
# individually above and elsewhere in this suite.
sh -n tools/halving-loop.sh || { echo "FAIL - halving-loop.sh syntax"; exit 1; }
bash -n tools/run-arms.sh || { echo "FAIL - run-arms.sh syntax"; exit 1; }
ok "shell runners: halving-loop.sh and run-arms.sh parse cleanly (execution is a multi-hour training run, not a suite test)"

# Artifact integrity (improvement-hunt A1/A2/A3): deliberately
# corrupted checkpoints, CPAK artifacts and paged chunks must be
# refused cleanly — named diagnostic, nonzero exit, no crash, no
# silently wrong weights. Chunk metadata (scale, shape) is bound
# into the chunk digest, and the page cache cross-checks chunk
# headers against the manifest record.
"$CORDON" build runtime/tensor.cor runtime/lm.cor runtime/packed.cor core/memory.cor core/contracts.cor core/chunks.cor tools/ckptguard.cor -o /tmp/cordon-ckptguard > /dev/null || { echo "FAIL - ckptguard build"; exit 1; }
/tmp/cordon-ckptguard --ckpt /tmp/cordon-gbase.cmodel --bin /tmp/cmp_bin.cmodel --pak /tmp/cordon-tiny8.cpak --chunks /tmp/cordon-tinychunks --pack /tmp/cordon-pack --pinfer /tmp/cordon-pinfer --eval datasets/eval/heldout.txt > /tmp/cordon-ckptguard.log 2>&1 || { echo "FAIL - ckptguard"; cat /tmp/cordon-ckptguard.log; exit 1; }
grep -q "ALL CKPTGUARD PROOFS PASSED" /tmp/cordon-ckptguard.log || { echo "FAIL - ckptguard incomplete"; cat /tmp/cordon-ckptguard.log; exit 1; }
ok "artifact integrity: corrupted checkpoints/CPAK/chunks refused cleanly, chunk metadata bound into digests (A1/A2/A3)"

# Eval harness build: tests/v1_eval.cor must always build. The
# 2026-12-31 main defect (one/v1/pandora.cor reads PandoraHit.atom,
# missing from tools/pandora_client.cor) passed a 130/130 suite
# because nothing in the suite built the harness. Build it here so
# a broken harness can never pass silently again.
"$CORDON" build core/contracts.cor core/ledger.cor core/nodus.cor core/aki.cor core/governor.cor core/mar.cor inf/inf_core.cor inf/inf_memory.cor inf/inf_ckpt.cor inf/inf_data.cor inf/inf_exec.cor inf/inf_collab.cor tools/affect/affect.cor one/one_nodus.cor one/one_data.cor one/one_train.cor one/one_pointer.cor one/one_engine.cor one/one_server.cor one/one_rc5_data.cor dataset/cds_format.cor dataset/cds_import.cor dataset/cds_train.cor one/model01_inputs.cor one/model01_assist.cor one/v1/affect.cor one/v1/assistant.cor one/v1/checkpoint.cor one/v1/pandora.cor one/v1/retrieve.cor one/v1/state.cor one/v1/tools.cor one/v1/view.cor one/v1/webgate.cor tools/pandora_client.cor tools/webgate_client.cor tests/v1_eval.cor -o /tmp/cordon-v1eval > /dev/null || { echo "FAIL - v1_eval harness build"; exit 1; }
ok "eval harness builds: tests/v1_eval.cor compiles against the current tree"

# CTP: TOKP1 packed-corpus direct training must be bit-identical to
# text training (project brief acceptance gate). The frozen tokeniser
# reference is built the way tools/run-arms.sh builds it (a train run
# whose checkpoint freezes the merges; 5 steps instead of 0 so the
# saved optimiser state is non-zero - a step-0 binary checkpoint's
# zeroed Adam payload has multi-MB newline-free stretches and
# lm_load_any's whole-file line split is quadratic in line length).
# The reference tokeniser is trained on Alice: BPE on the 2.7 KB test
# corpus saturates at 389 merges, short of the declaration's 512, and
# --merges-from rightly refuses a short tokeniser; the tiny corpus is
# packed with the Alice tokeniser instead, and the two 30-step f32
# runs must produce byte-identical checkpoints.
"$CORDON" build runtime/tensor.cor runtime/lm.cor tools/tokpack.cor -o /tmp/cordon-tokpack > /dev/null || { echo "FAIL - tokpack build"; exit 1; }
"$CORDON" train examples/lm_arms.cor --data datasets/prepared/alice.txt --steps 5 --out /tmp/cordon-ctp-ref.cmodel --binary 1 --f32 1 > /dev/null 2>&1 || { echo "FAIL - CTP tokeniser reference"; exit 1; }
/tmp/cordon-tokpack pack --ckpt /tmp/cordon-ctp-ref.cmodel --in tests/corpus.txt --out /tmp/cordon-ctp.tokp > /dev/null || { echo "FAIL - CTP pack"; exit 1; }
"$CORDON" train examples/lm_arms.cor --data tests/corpus.txt --steps 30 --out /tmp/cordon-ctp-text.cmodel --binary 1 --f32 1 --merges-from /tmp/cordon-ctp-ref.cmodel > /dev/null 2>&1 || { echo "FAIL - CTP text run"; exit 1; }
"$CORDON" train examples/lm_arms.cor --data /tmp/cordon-ctp.tokp --steps 30 --out /tmp/cordon-ctp-pack.cmodel --binary 1 --f32 1 --tokp 1 --merges-from /tmp/cordon-ctp-ref.cmodel > /tmp/cordon-ctp-pack.log 2>&1 || { echo "FAIL - CTP packed run"; cat /tmp/cordon-ctp-pack.log; exit 1; }
CTP_T=$(sha256sum /tmp/cordon-ctp-text.cmodel | awk '{print $1}')
CTP_P=$(sha256sum /tmp/cordon-ctp-pack.cmodel | awk '{print $1}')
[ "$CTP_T" = "$CTP_P" ] || { echo "FAIL - CTP direct-training divergence: text $CTP_T vs pack $CTP_P"; exit 1; }
ok "CTP: TOKP1 packed-corpus training is byte-identical to text training (sha $CTP_T)"
# a packed run must refuse a tokeniser the pack was not made with
# (same declaration, different corpus -> different merges, same count)
"$CORDON" train examples/lm_arms.cor --data datasets/prepared/pride.txt --steps 5 --out /tmp/cordon-ctp-other.cmodel --binary 1 --f32 1 > /dev/null 2>&1 || { echo "FAIL - CTP other-tokeniser reference"; exit 1; }
if "$CORDON" train examples/lm_arms.cor --data /tmp/cordon-ctp.tokp --steps 1 --out /tmp/cordon-ctp-bad.cmodel --binary 1 --f32 1 --tokp 1 --merges-from /tmp/cordon-ctp-other.cmodel > /tmp/cordon-ctp-bad.log 2>&1; then
    echo "FAIL - CTP accepted a pack with a mismatched tokeniser"; exit 1
fi
grep -q "tokeniser mismatch" /tmp/cordon-ctp-bad.log || { echo "FAIL - CTP mismatch refusal gave the wrong diagnostic:"; cat /tmp/cordon-ctp-bad.log; exit 1; }
ok "CTP: packed training refuses a mismatched tokeniser"

# --- v1.9.0 audit regressions ---------------------------------------
# Nodus authority: forged, expired, revoked and cross-proposal
# decisions must be refused by nod_promote and nod_resolve.
"$CORDON" build core/contracts.cor core/ledger.cor core/nodus.cor core/aki.cor core/gaia.cor core/governor.cor tests/nodus_authority.cor -o /tmp/cordon-nodus-auth > /dev/null || { echo "FAIL - nodus authority build"; exit 1; }
/tmp/cordon-nodus-auth > /tmp/cordon-nodus-auth.log 2>&1 || { echo "FAIL - nodus authority proofs"; cat /tmp/cordon-nodus-auth.log; exit 1; }
grep -q "ALL NODUS AUTHORITY PROOFS PASSED" /tmp/cordon-nodus-auth.log || { echo "FAIL - nodus authority incomplete"; cat /tmp/cordon-nodus-auth.log; exit 1; }
ok "nodus authority: forged, expired, revoked and cross-proposal decisions refused by nod_promote and nod_resolve"

# TOKP genqual isolation: a prompt blocked as plain text must also
# be refused after packing. Reuse the CTP tokenizer reference.
printf 'ordinary village prose about work and weather. John has three apples. He gives one apple to Mary. John now has two apples in his basket. more ordinary words follow here.\n' > /tmp/cordon-tokp-gq.txt
/tmp/cordon-tokpack pack --ckpt /tmp/cordon-ctp-ref.cmodel --in /tmp/cordon-tokp-gq.txt --out /tmp/cordon-tokp-gq.tokp > /dev/null || { echo "FAIL - tokp genqual pack"; exit 1; }
if "$CORDON" train examples/lm_arms.cor --data /tmp/cordon-tokp-gq.tokp --steps 1 --out /tmp/cordon-tokp-gq.cmodel --binary 1 --f32 1 --tokp 1 --merges-from /tmp/cordon-ctp-ref.cmodel > /tmp/cordon-tokp-gq.log 2>&1; then
    echo "FAIL - contaminated TOKP pack was allowed to train"; cat /tmp/cordon-tokp-gq.log; exit 1
fi
grep -q "GENQUAL ISOLATION VIOLATION" /tmp/cordon-tokp-gq.log || { echo "FAIL - tokp genqual refusal missing"; cat /tmp/cordon-tokp-gq.log; exit 1; }
ok "genqual isolation: contaminated TOKP pack refused on decode"

# CWD-independent eval isolation: embedding the frozen heldout
# corpus must still be refused when train is invoked from /tmp.
ROOT=$(pwd)
{
    printf 'prefix text that is not itself the eval corpus.\n'
    cat datasets/eval/heldout.txt
    printf '\nsuffix text after the embedded heldout corpus.\n'
} > /tmp/cordon-cwd-embed.txt
if (cd /tmp && "$ROOT/build/cordon" train "$ROOT/examples/lm_train.cor" --data /tmp/cordon-cwd-embed.txt --steps 1 --out /tmp/cordon-cwd.cmodel) > /tmp/cordon-cwd.err 2>&1; then
    echo "FAIL - cwd=/tmp trained on embedded heldout text"; cat /tmp/cordon-cwd.err; exit 1
fi
grep -q "DATASET ISOLATION VIOLATION" /tmp/cordon-cwd.err || { echo "FAIL - cwd isolation message missing"; cat /tmp/cordon-cwd.err; exit 1; }
ok "isolation: embedded heldout refused even when train runs from /tmp"

# distil --eval is pinned to evalproto-1 unless --research is explicit.
if "$CORDON" distil examples/lm_train.cor --teacher /tmp/cmp_bin.cmodel --data tests/corpus.txt --steps 1 --out /tmp/cordon-distil-unpinned.cmodel --eval tests/corpus.txt > /tmp/cordon-distil-unpinned.log 2>&1; then
    echo "FAIL - distil --eval accepted unpinned data"; cat /tmp/cordon-distil-unpinned.log; exit 1
fi
grep -q "DISTIL REFUSED" /tmp/cordon-distil-unpinned.log || { echo "FAIL - distil pin refusal missing"; cat /tmp/cordon-distil-unpinned.log; exit 1; }
ok "distil --eval: unpinned corpus refused by default"
"$CORDON" distil examples/lm_train.cor --teacher /tmp/cmp_bin.cmodel --data tests/corpus.txt --steps 5 --width 16 --out /tmp/cordon-distil-research.cmodel --eval tests/corpus.txt --epsilon 100 --research > /tmp/cordon-distil-research.log 2>&1 || { echo "FAIL - distil --research run"; cat /tmp/cordon-distil-research.log; exit 1; }
grep -q "DISTIL RESEARCH" /tmp/cordon-distil-research.log || { echo "FAIL - distil research label missing"; cat /tmp/cordon-distil-research.log; exit 1; }
grep -q "ESSENCE PROOF (research)" /tmp/cordon-distil-research.log || { echo "FAIL - research score labelled as protocol"; cat /tmp/cordon-distil-research.log; exit 1; }
if grep -q "ESSENCE PROOF (evalproto-1)" /tmp/cordon-distil-research.log; then
    echo "FAIL - research distil claimed evalproto-1"; cat /tmp/cordon-distil-research.log; exit 1
fi
ok "distil --eval --research: unpinned scoring labelled research, never evalproto-1"

# genqual-2 scores only the sealed set and prints the true denominator.
/tmp/cordon-genquality --ckpt /tmp/cordon-full.cmodel --vocab-data tests/corpus.txt --battery 2 > /tmp/cordon-genquality2.log 2>&1 || { echo "FAIL - genquality battery 2"; cat /tmp/cordon-genquality2.log; exit 1; }
grep -q "SEALED BATTERY genqual-2" /tmp/cordon-genquality2.log || { echo "FAIL - genqual-2 header missing"; cat /tmp/cordon-genquality2.log; exit 1; }
[ "$(grep -c 'battery [0-9]' /tmp/cordon-genquality2.log)" = "16" ] || { echo "FAIL - genqual-2 did not execute exactly 16 items"; cat /tmp/cordon-genquality2.log; exit 1; }
grep -Eq "BATTERY TOTAL: [0-9]+/16$" /tmp/cordon-genquality2.log || { echo "FAIL - genqual-2 denominator"; cat /tmp/cordon-genquality2.log; exit 1; }
ok "genquality --battery 2: scores only genqual-2, 16 items, denominator /16"

# Reserve Cell: --reserve and --refs protect a budget share.
printf 'quokka xylophone fjord unique rareterm\n' > /tmp/cordon-reserve-refs.txt
/tmp/cordon-battery condense --in datasets/prepared/curriculum.txt --target 20000 --reserve 100 --refs /tmp/cordon-reserve-refs.txt --out /tmp/cordon-battery-reserve.txt --manifest /tmp/cordon-battery-reserve.manifest > /tmp/cordon-battery-reserve.log 2>&1 || { echo "FAIL - battery reserve condense"; cat /tmp/cordon-battery-reserve.log; exit 1; }
RT=$(awk '/^reserve_target_bytes/{print $2}' /tmp/cordon-battery-reserve.manifest)
[ "$RT" = "2000" ] || { echo "FAIL - reserve target bytes: $RT (want 2000 = 10% of 20000)"; cat /tmp/cordon-battery-reserve.manifest; exit 1; }
grep -q "reserve bytes:" /tmp/cordon-battery-reserve.log || { echo "FAIL - reserve accounting missing from condense output"; cat /tmp/cordon-battery-reserve.log; exit 1; }
ok "battery Reserve Cell: --reserve 100 --refs protects 2000 of 20000 bytes"

# Script hygiene: portable repo root, no dummy protocol reference,
# ratchet refuses to mint a promotion key by default.
grep -q '/home/hatch/workspace/cordon' tools/run-arms.sh && { echo "FAIL - run-arms.sh still hardcodes a host path"; exit 1; }
grep -q 'dirname' tools/run-arms.sh || { echo "FAIL - run-arms.sh does not resolve the repo root from the script"; exit 1; }
grep -q -- '--reference 99' tools/run-arms.sh && { echo "FAIL - run-arms.sh still masks gate failures with --reference 99"; exit 1; }
ok "run-arms.sh: repo-relative root, protocol scoring separated from research probes"
if sh tools/ratchet-loop.sh > /tmp/cordon-ratchet-nokey.log 2>&1; then
    echo "FAIL - ratchet-loop minted a promotion key by default"; cat /tmp/cordon-ratchet-nokey.log; exit 1
fi
grep -q "RATCHET REFUSED" /tmp/cordon-ratchet-nokey.log || { echo "FAIL - ratchet key refusal missing"; cat /tmp/cordon-ratchet-nokey.log; exit 1; }
ok "ratchet-loop.sh: refuses to promote without an external key or explicit ephemeral opt-in"

# C1000: native ultra-dense format, compressed inference, RAM, n-gram, unseen reasoning
# The .c1000 stack is Cordon source only: no handwritten C++ for the feature.
for f in runtime/c1000.cor runtime/c1000_train.cor tools/c1000.cor; do
    test -f "$f" || { echo "FAIL - missing Cordon source $f"; exit 1; }
done
if ls runtime/c1000.cpp runtime/c1000.hpp tools/c1000.cpp 2>/dev/null | grep -q .; then
    echo "FAIL - handwritten C++ .c1000 source is not allowed"; exit 1
fi
ok "c1000 stack is written in Cordon (.cor), compiled by cordon build"
"$CORDON" build runtime/tensor.cor runtime/lm.cor runtime/c1000.cor runtime/c1000_train.cor tools/c1000.cor -o /tmp/cordon-c1000 > /dev/null || { echo "FAIL - c1000 build"; exit 1; }
/tmp/cordon-c1000 prove > /tmp/cordon-c1000-prove.log 2>&1 || { echo "FAIL - c1000 prove"; cat /tmp/cordon-c1000-prove.log; exit 1; }
grep -q "ok - range coder roundtrip" /tmp/cordon-c1000-prove.log || { echo "FAIL - c1000 range coder"; cat /tmp/cordon-c1000-prove.log; exit 1; }
ok "c1000 codec: fp16 and Order-0 range coder round-trip"
/tmp/cordon-c1000 train --data tests/corpus.txt --eval tests/corpus.txt --out /tmp/cordon-tiny.c1000 --steps 8 --L 2 --D 16 --H 2 --MLP 32 --S 16 --remb 4 --rpos 2 --rattn 3 --rmlp 3 --batch 2 > /tmp/cordon-c1000-train.log 2>&1 || { echo "FAIL - c1000 train"; cat /tmp/cordon-c1000-train.log; exit 1; }
grep -q "SAVED /tmp/cordon-tiny.c1000" /tmp/cordon-c1000-train.log || { echo "FAIL - c1000 train did not save"; cat /tmp/cordon-c1000-train.log; exit 1; }
test -f /tmp/cordon-tiny.c1000.prov || { echo "FAIL - c1000 provenance missing"; exit 1; }
grep -q "ckpt_sha256" /tmp/cordon-tiny.c1000.prov || { echo "FAIL - c1000 provenance lacks hash"; exit 1; }
ok "c1000 train/pack: tiny artifact + provenance written"
if /tmp/cordon-c1000 train --data datasets/eval/heldout.txt --eval tests/corpus.txt --out /tmp/cordon-iso.c1000 --steps 1 > /tmp/cordon-c1000-iso.log 2>&1; then
    echo "FAIL - c1000 trained on the frozen eval corpus"; exit 1
fi
grep -q "DATASET ISOLATION VIOLATION" /tmp/cordon-c1000-iso.log || { echo "FAIL - c1000 isolation message missing"; cat /tmp/cordon-c1000-iso.log; exit 1; }
ok "c1000 isolation: training refuses the frozen eval corpus"
/tmp/cordon-c1000 eval --ckpt /tmp/cordon-tiny.c1000 --data tests/corpus.txt --windows 8 > /tmp/cordon-c1000-eval.log 2>&1 || { echo "FAIL - c1000 eval"; cat /tmp/cordon-c1000-eval.log; exit 1; }
grep -q "MODE native" /tmp/cordon-c1000-eval.log || { echo "FAIL - c1000 eval not native"; cat /tmp/cordon-c1000-eval.log; exit 1; }
grep -q "PEAK_RSS_KB" /tmp/cordon-c1000-eval.log || { echo "FAIL - c1000 eval missing peak RSS"; exit 1; }
ok "c1000 fresh-process native eval reports held-out loss and VmHWM"
/tmp/cordon-c1000 equiv --ckpt /tmp/cordon-tiny.c1000 --data tests/corpus.txt > /tmp/cordon-c1000-equiv.log 2>&1 || { echo "FAIL - c1000 equiv"; cat /tmp/cordon-c1000-equiv.log; exit 1; }
grep -q "EQUIV OK" /tmp/cordon-c1000-equiv.log || { echo "FAIL - c1000 equivalence"; cat /tmp/cordon-c1000-equiv.log; exit 1; }
MX=$(awk '/^MAX_LOGIT_DIFF/{print $2}' /tmp/cordon-c1000-equiv.log)
awk -v d="$MX" 'BEGIN { exit !(d <= 0.0001) }' || { echo "FAIL - logit diff $MX"; exit 1; }
ok "c1000 native vs materialized dense: max logit diff $MX, loss match"
/tmp/cordon-c1000 ram --ckpt /tmp/cordon-tiny.c1000 --data tests/corpus.txt --mode native > /tmp/cordon-c1000-ram-n.log 2>&1 || { echo "FAIL - c1000 ram native"; cat /tmp/cordon-c1000-ram-n.log; exit 1; }
/tmp/cordon-c1000 ram --ckpt /tmp/cordon-tiny.c1000 --data tests/corpus.txt --mode dense > /tmp/cordon-c1000-ram-d.log 2>&1 || { echo "FAIL - c1000 ram dense"; cat /tmp/cordon-c1000-ram-d.log; exit 1; }
RN=$(awk '/^PEAK_RSS_KB/{print $2}' /tmp/cordon-c1000-ram-n.log)
RD=$(awk '/^PEAK_RSS_KB/{print $2}' /tmp/cordon-c1000-ram-d.log)
[ "$RN" -gt 0 ] && [ "$RD" -gt 0 ] || { echo "FAIL - peak RSS not measured: native $RN dense $RD"; exit 1; }
ok "c1000 peak RAM measured: native VmHWM ${RN} kB, materialized VmHWM ${RD} kB"
/tmp/cordon-c1000 ngram --train datasets/prepared/english-books.txt --eval datasets/eval/heldout.txt --windows 8 > /tmp/cordon-c1000-ngram.log 2>&1 || { echo "FAIL - c1000 ngram"; cat /tmp/cordon-c1000-ngram.log; exit 1; }
grep -q "BYTE_UNIGRAM_8W" /tmp/cordon-c1000-ngram.log || { echo "FAIL - ngram unigram missing"; exit 1; }
grep -q "BYTE_FOURGRAM_8W" /tmp/cordon-c1000-ngram.log || { echo "FAIL - ngram 4-gram missing"; exit 1; }
U=$(awk '/^BYTE_UNIGRAM_8W/{print $2}' /tmp/cordon-c1000-ngram.log)
F=$(awk '/^BYTE_FOURGRAM_8W/{print $2}' /tmp/cordon-c1000-ngram.log)
R=$(awk '/^BYTE_RANDOM/{print $2}' /tmp/cordon-c1000-ngram.log)
awk -v u="$U" -v f="$F" -v r="$R" 'BEGIN { exit !(u < r && f < u) }' || { echo "FAIL - ngram control order random $R unigram $U 4gram $F"; cat /tmp/cordon-c1000-ngram.log; exit 1; }
ok "n-gram control: 4-gram $F beats unigram $U beats random $R on held-out windows"
/tmp/cordon-c1000 reason --ckpt /tmp/cordon-tiny.c1000 > /tmp/cordon-c1000-reason.log 2>&1 || { echo "FAIL - c1000 reason"; cat /tmp/cordon-c1000-reason.log; exit 1; }
grep -q "REASON ISOLATION OK" /tmp/cordon-c1000-reason.log || { echo "FAIL - reason isolation"; cat /tmp/cordon-c1000-reason.log; exit 1; }
grep -q "REASON TOTAL" /tmp/cordon-c1000-reason.log || { echo "FAIL - reason total missing"; cat /tmp/cordon-c1000-reason.log; exit 1; }
grep -q "logprob=" /tmp/cordon-c1000-reason.log || { echo "FAIL - reason logprob missing"; exit 1; }
ok "unseen reasoning harness scores .c1000 with isolation, pass/fail and log-prob"
/tmp/cordon-c1000 reason --ckpt /tmp/cordon-full.cmodel > /tmp/cordon-c1000-reason-cm.log 2>&1 || { echo "FAIL - cmodel reason"; cat /tmp/cordon-c1000-reason-cm.log; exit 1; }
grep -q "REASON TOTAL" /tmp/cordon-c1000-reason-cm.log || { echo "FAIL - cmodel reason total missing"; cat /tmp/cordon-c1000-reason-cm.log; exit 1; }
ok "unseen reasoning harness scores .cmodel artifacts on the same suite"

# Foundation language extensions: u8, bitwise, for/parallel-for, binary I/O
"$CORDON" run tests/lang_ext.cor > /tmp/cordon-lang-ext.out || { echo "FAIL - language extensions"; cat /tmp/cordon-lang-ext.out; exit 1; }
grep -q "LANG EXT OK" /tmp/cordon-lang-ext.out || { echo "FAIL - language extensions incomplete"; cat /tmp/cordon-lang-ext.out; exit 1; }
ok "language extensions: u8, bitwise, for/parallel-for, binary I/O"

# Foundation + Essence: synth engine, skill keys, multimodal smoke, distill, certify
FD_FILES="foundation/nn.cor foundation/ckpt.cor foundation/model.cor foundation/train.cor foundation/bpe.cor foundation/infer.cor foundation/skillkeys.cor foundation/skills.cor foundation/relate.cor foundation/synth.cor foundation/data.cor foundation/modality.cor foundation/image.cor foundation/audio.cor foundation/video.cor foundation/recon.cor essence/distil.cor essence/certify.cor foundation/protocol.cor foundation/cli.cor"
"$CORDON" check $FD_FILES > /dev/null || { echo "FAIL - check Foundation/Essence sources"; exit 1; }
ok "check Foundation + Essence sources"
"$CORDON" build $FD_FILES -o /tmp/cordon-foundation > /dev/null || { echo "FAIL - build Foundation CLI"; exit 1; }
/tmp/cordon-foundation synth > /tmp/cordon-synth.log 2>&1 || { echo "FAIL - synthetic data engine"; cat /tmp/cordon-synth.log; exit 1; }
grep -q "SYNTH OK" /tmp/cordon-synth.log || { echo "FAIL - synth verification"; cat /tmp/cordon-synth.log; exit 1; }
ok "synthetic data engine: verified skill-keyed train/heldout with zero overlap"
/tmp/cordon-foundation smoke > /tmp/cordon-fd-smoke.log 2>&1 || { echo "FAIL - Foundation/Essence smoke"; cat /tmp/cordon-fd-smoke.log; exit 1; }
grep -q "FOUNDATION SMOKE OK" /tmp/cordon-fd-smoke.log || { echo "FAIL - Foundation smoke incomplete"; cat /tmp/cordon-fd-smoke.log; exit 1; }
grep -q "skill keys OK" /tmp/cordon-fd-smoke.log || { echo "FAIL - skill keys"; cat /tmp/cordon-fd-smoke.log; exit 1; }
grep -q "relate closure OK" /tmp/cordon-fd-smoke.log || { echo "FAIL - relation closure"; cat /tmp/cordon-fd-smoke.log; exit 1; }
grep -q "CERT foundation" /tmp/cordon-fd-smoke.log || { echo "FAIL - foundation certification"; cat /tmp/cordon-fd-smoke.log; exit 1; }
grep -q "CERT essence" /tmp/cordon-fd-smoke.log || { echo "FAIL - essence certification"; cat /tmp/cordon-fd-smoke.log; exit 1; }
ok "Foundation/Essence smoke: train, multimodal recon, distill, certify"

# 4.72M BPE-768 protocol: config, tokenizer load, train/eval, TSV relate, 12 probes, Essence
/tmp/cordon-foundation config > /tmp/cordon-fd-config.log 2>&1 || { echo "FAIL - Foundation protocol config"; cat /tmp/cordon-fd-config.log; exit 1; }
grep -q "PROTOCOL V=768 L=6 D=256 H=8 MLP=640 S_max=128" /tmp/cordon-fd-config.log || { echo "FAIL - protocol dims"; cat /tmp/cordon-fd-config.log; exit 1; }
grep -q "params=4721920" /tmp/cordon-fd-config.log || { echo "FAIL - 4.72M param count"; cat /tmp/cordon-fd-config.log; exit 1; }
ok "Foundation protocol config: V=768 L=6 D=256 H=8 MLP=640 S_max=128, 4,721,920 params"
/tmp/cordon-foundation bpe-train --data tests/corpus.txt --merges 64 --clip 2672 --out /tmp/cordon-bpe.merges > /tmp/cordon-bpe-train.log 2>&1 || { echo "FAIL - BPE train"; cat /tmp/cordon-bpe-train.log; exit 1; }
grep -q "BPE TRAIN" /tmp/cordon-bpe-train.log || { echo "FAIL - BPE train output"; cat /tmp/cordon-bpe-train.log; exit 1; }
# Same merge table can be loaded from a native .cmodel checkpoint.
/tmp/cordon-foundation train --data tests/corpus.txt --cmodel /tmp/cordon-full.cmodel --V 768 --L 1 --D 16 --H 2 --MLP 32 --S 16 --steps 2 --out /tmp/cordon-fd-proto.cfnd --text-only 1 > /tmp/cordon-fd-proto-train.log 2>&1 || { echo "FAIL - protocol train from .cmodel tokenizer"; cat /tmp/cordon-fd-proto-train.log; exit 1; }
grep -q "BPE loaded" /tmp/cordon-fd-proto-train.log || { echo "FAIL - .cmodel BPE load"; cat /tmp/cordon-fd-proto-train.log; exit 1; }
grep -q "SAVED /tmp/cordon-fd-proto.cfnd" /tmp/cordon-fd-proto-train.log || { echo "FAIL - protocol CFND save"; cat /tmp/cordon-fd-proto-train.log; exit 1; }
ok "Foundation loads BPE merges from .cmodel and trains a CFND checkpoint"
/tmp/cordon-foundation eval --ckpt /tmp/cordon-fd-proto.cfnd --cmodel /tmp/cordon-full.cmodel --data datasets/eval/heldout.txt --S 64 --windows 8 > /tmp/cordon-fd-eval8.log 2>&1 || { echo "FAIL - heldout 8w"; cat /tmp/cordon-fd-eval8.log; exit 1; }
grep -q "HELDOUT_8W" /tmp/cordon-fd-eval8.log || { echo "FAIL - 8w label"; cat /tmp/cordon-fd-eval8.log; exit 1; }
/tmp/cordon-foundation eval --ckpt /tmp/cordon-fd-proto.cfnd --cmodel /tmp/cordon-full.cmodel --data datasets/eval/heldout.txt --S 64 --windows 32 > /tmp/cordon-fd-eval32.log 2>&1 || { echo "FAIL - heldout 32w"; cat /tmp/cordon-fd-eval32.log; exit 1; }
grep -q "HELDOUT_32W" /tmp/cordon-fd-eval32.log || { echo "FAIL - 32w label"; cat /tmp/cordon-fd-eval32.log; exit 1; }
/tmp/cordon-foundation eval --ckpt /tmp/cordon-fd-proto.cfnd --cmodel /tmp/cordon-full.cmodel --data datasets/eval/heldout.txt --S 64 --windows 0 > /tmp/cordon-fd-evalfull.log 2>&1 || { echo "FAIL - heldout full"; cat /tmp/cordon-fd-evalfull.log; exit 1; }
grep -q "HELDOUT_FULL" /tmp/cordon-fd-evalfull.log || { echo "FAIL - full heldout label"; cat /tmp/cordon-fd-evalfull.log; exit 1; }
ok "Foundation eval: S=64 8w / 32w / full heldout.txt"
/tmp/cordon-foundation relate --ckpt /tmp/cordon-fd-proto.cfnd --cmodel /tmp/cordon-full.cmodel --tsv tests/relate_unseen.tsv > /tmp/cordon-fd-relate.log 2>&1 || { echo "FAIL - TSV relate"; cat /tmp/cordon-fd-relate.log; exit 1; }
grep -q "RELATE TOTAL" /tmp/cordon-fd-relate.log || { echo "FAIL - relate total"; cat /tmp/cordon-fd-relate.log; exit 1; }
ok "Foundation TSV relational-linkage eval on unseen suite"
/tmp/cordon-foundation reason --ckpt /tmp/cordon-fd-proto.cfnd --cmodel /tmp/cordon-full.cmodel > /tmp/cordon-fd-reason.log 2>&1 || { echo "FAIL - Foundation reason"; cat /tmp/cordon-fd-reason.log; exit 1; }
grep -q "REASON ISOLATION OK" /tmp/cordon-fd-reason.log || { echo "FAIL - reason isolation"; cat /tmp/cordon-fd-reason.log; exit 1; }
grep -q "REASON TOTAL" /tmp/cordon-fd-reason.log || { echo "FAIL - reason total"; cat /tmp/cordon-fd-reason.log; exit 1; }
[ "$(grep -c '^REASON \(copy\|pattern\|sequence\|arithmetic\|syntax\) ' /tmp/cordon-fd-reason.log)" = "12" ] || { echo "FAIL - expected 12 reasoning probes"; cat /tmp/cordon-fd-reason.log; exit 1; }
ok "Foundation scores the 12 unseen reasoning probes"
/tmp/cordon-foundation distil --teacher /tmp/cordon-fd-proto.cfnd --cmodel /tmp/cordon-full.cmodel --data tests/corpus.txt --steps 2 --out /tmp/cordon-fd-ess.cfnd > /tmp/cordon-fd-distil.log 2>&1 || { echo "FAIL - Essence distil"; cat /tmp/cordon-fd-distil.log; exit 1; }
grep -q "DISTIL SAVED" /tmp/cordon-fd-distil.log || { echo "FAIL - distil save"; cat /tmp/cordon-fd-distil.log; exit 1; }
/tmp/cordon-foundation certify --ckpt /tmp/cordon-fd-proto.cfnd --cmodel /tmp/cordon-full.cmodel --data tests/corpus.txt --S 16 > /tmp/cordon-fd-cert.log 2>&1 || { echo "FAIL - certify foundation"; cat /tmp/cordon-fd-cert.log; exit 1; }
grep -q "CERT foundation" /tmp/cordon-fd-cert.log || { echo "FAIL - certify foundation label"; cat /tmp/cordon-fd-cert.log; exit 1; }
/tmp/cordon-foundation certify --ckpt /tmp/cordon-fd-ess.cfnd --cmodel /tmp/cordon-full.cmodel --data tests/corpus.txt --S 16 > /tmp/cordon-fd-cert-ess.log 2>&1 || { echo "FAIL - certify essence"; cat /tmp/cordon-fd-cert-ess.log; exit 1; }
grep -q "CERT essence" /tmp/cordon-fd-cert-ess.log || { echo "FAIL - certify essence label"; cat /tmp/cordon-fd-cert-ess.log; exit 1; }
ok "Essence distil + certify on the trained CFND checkpoint"

# Capability-first research harness: documented source list must compile.
"$CORDON" build foundation/nn.cor foundation/ckpt.cor foundation/model.cor foundation/train.cor foundation/infer.cor tools/foundation_capability.cor -o /tmp/cordon-foundation-capability > /dev/null || { echo "FAIL - foundation capability build"; exit 1; }
ok "Foundation capability harness builds from the documented .cor sources"

echo ""
echo "ALL $PASS TESTS PASSED"
