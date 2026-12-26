#!/bin/sh
# halving-loop.sh — Andrei's essence loop, as a governed cycle.
#
#   gen 0:  train the big teacher on the real library (f32)
#   gen n:  distil to ~half the parameters -> ESSENCE PROOF on the
#           frozen protocol corpus -> retrain the student on the
#           library -> the student becomes the next teacher
#
# The loop STOPS at the first failed essence proof and keeps the
# last proven generation as halving/current.cmodel. It never
# promotes anything anywhere: every artifact stays in halving/ as a
# candidate with provenance. Run on the VPS under modula-agent-run:
#   modula-agent-run sh tools/halving-loop.sh
#
# Expected wall time on the VPS: most of a day. Each generation logs
# its own line to halving-loop.log as it lands.

set -u
cd "$(dirname "$0")/.."
# The corpus lives OUTSIDE the repo on the training host (it is a
# large derived artifact; repo syncs must never delete it). Override
# with CORDON_DATA when launching elsewhere.
DATA=${CORDON_DATA:-datasets/prepared/real-library.txt}
EVAL=datasets/eval/heldout.txt
WORK=halving
mkdir -p "$WORK"
LOG="$WORK/halving-loop.log"
EPSILON=0.10

say() { echo "$@" | tee -a "$LOG"; }

# Wait for the 3,000-step medium run to finish first (CPU courtesy),
# but not forever: gen 0 does not depend on it.
WAITED=0
while [ ! -f /root/cordon-train/m3000.cmodel ] && [ "$WAITED" -lt 10800 ]; do
  sleep 120
  WAITED=$((WAITED + 120))
done
say "HALVING LOOP START $(date -u +%FT%TZ) (waited ${WAITED}s for the medium run)"

# Fresh toolchain from this tree.
sh bootstrap/build.sh >> "$LOG" 2>&1 || { say "BUILD FAILED"; exit 1; }
CORDON=./build/cordon

# ---- generation 0: the teacher ----
if [ ! -f "$WORK/gen0.cmodel" ]; then
  say "GEN 0: training teacher (width 192, 1500 steps, f32, real library)"
  "$CORDON" train examples/lm_gen0.cor --data "$DATA" --steps 1500 \
    --out "$WORK/gen0.cmodel" --binary 1 --f32 1 >> "$LOG" 2>&1 \
    || { say "GEN 0 TRAINING FAILED"; exit 1; }
fi
TEACHER="$WORK/gen0.cmodel"
"$CORDON" build runtime/tensor.cor runtime/lm.cor tools/govern.cor -o "$WORK/govern" >> "$LOG" 2>&1
T_SCORE=$("$WORK/govern" evaluate --ckpt "$TEACHER" --data "$EVAL" | grep heldout | awk '{print $2}')
say "GEN 0: teacher frozen-eval heldout $T_SCORE"
cp "$TEACHER" "$WORK/current.cmodel"
GEN=0

# ---- generations 1..3: halve, prove, retrain ----
for SPEC in "1 132" "2 92" "3 64"; do
  GEN=$(echo $SPEC | awk '{print $1}')
  WIDTH=$(echo $SPEC | awk '{print $2}')
  STUDENT="$WORK/gen${GEN}.cmodel"
  say "GEN $GEN: distilling teacher -> width $WIDTH"
  "$CORDON" distil examples/lm_gen0.cor --teacher "$TEACHER" --data "$DATA" \
    --steps 600 --width "$WIDTH" --out "$STUDENT" \
    --eval "$EVAL" --epsilon "$EPSILON" >> "$LOG" 2>&1 \
    || { say "GEN $GEN: DISTIL RUN FAILED — loop stops, current stays gen $((GEN-1))"; exit 1; }
  if ! grep -q "ESSENCE PROOF: PASS" "$LOG"; then
    :
  fi
  # The proof verdict for THIS generation is the last one printed.
  LAST_PROOF=$(grep "ESSENCE PROOF:" "$LOG" | tail -1)
  say "GEN $GEN: $LAST_PROOF"
  case "$LAST_PROOF" in
    *"ESSENCE PROOF: PASS"*) ;;
    *) say "GEN $GEN: essence proof FAILED — loop stops, current stays at the last proven generation"; exit 0 ;;
  esac
  say "GEN $GEN: retraining the student on the library (600 steps, f32)"
  RETRAINED="$WORK/gen${GEN}r.cmodel"
  "$CORDON" train examples/lm_gen0.cor --data "$DATA" --steps 600 \
    --resume "$STUDENT" --out "$RETRAINED" --binary 1 --f32 1 >> "$LOG" 2>&1 \
    || { say "GEN $GEN: RETRAIN FAILED — loop stops"; exit 1; }
  S_SCORE=$("$WORK/govern" evaluate --ckpt "$RETRAINED" --data "$EVAL" | grep heldout | awk '{print $2}')
  say "GEN $GEN: retrained student frozen-eval heldout $S_SCORE (teacher was $T_SCORE)"
  TEACHER="$RETRAINED"
  T_SCORE="$S_SCORE"
  cp "$TEACHER" "$WORK/current.cmodel"
done

say "HALVING LOOP COMPLETE: 4 generations, current = gen $GEN retrained"
