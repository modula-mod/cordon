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
for f in examples/hello.cor examples/numeric_kernel.cor examples/tiny_lm.cor examples/tensor_kernel.cor compiler/cordon.cor; do
    "$CORDON" check "$f" > /dev/null || { echo "FAIL - check $f"; exit 1; }
    ok "check $f"
done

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

echo ""
echo "ALL $PASS TESTS PASSED"
