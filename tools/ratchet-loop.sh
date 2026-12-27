#!/bin/sh
# ratchet-loop.sh — the AUTOMATED RATCHET (Pandora wave 2, #10).
#
#   sh tools/ratchet-loop.sh --key <keyfile>
#   sh tools/ratchet-loop.sh --experiment-ephemeral-key
#
# One command runs the whole governed loop on the tiny curriculum
# corpus, inside this scratch tree:
#
#   gen 0:  train (width 64, f32) -> pack int4 CPAK -> measure the
#           PACKED artifact on the frozen corpus -> propose +
#           promote as the founding generation (signed govern
#           record).
#   gen n:  distil the current promoted artifact to a narrower
#           width (48 -> 36 -> 28) -> pack -> measure the PACKED
#           artifact -> GATE: promote (signed) only if
#               packed_heldout(gen n) <= packed_heldout(gen n-1) + 0.10
#           otherwise REJECT: no promotion record is written, the
#           lineage stays at the last promoted generation (that is
#           the rollback semantic — current never moves backwards),
#           and the loop stops, as the essence ratchet requires.
#
# The deciding metric is always the packed bytes' own frozen
# heldout (pack --eval, evalproto-1 windows) — a packed artifact
# never inherits the reference model's proof. The govern registry
# (ratchet/registry.txt) carries the signed lineage: proposals for
# every generation, PROMOTE records only for accepted ones.
#
# Key custody: this loop never silently generates a promotion key.
# Pass --key <file> (or RATCHET_KEY) for an external operator key.
# --experiment-ephemeral-key opts into a scratch key labelled
# NON-PRODUCTION so an automated loop cannot self-authorise a real
# promotion. In production, promotion keys are the human approver's
# custody and the autonomous learner stays PAUSED under Andrei's hold.
# Nothing in this script touches that staging.
#
# Packing note: this tree's CPAK int4 uses the per-tensor maxabs
# scale (the clip scale and the Huffman layer live in the
# pandora-huff scratch and are NOT in this tree), so gen artifacts
# are plain int4 CPAK — stated plainly, per the experiment brief.

set -u
cd "$(dirname "$0")/.."
DATA=datasets/prepared/curriculum.txt
EVAL=datasets/eval/heldout.txt
DECL=examples/ratchet.cor
WORK=ratchet
EPSILON=0.10
mkdir -p "$WORK"
LOG="$WORK/gate-log.txt"
REG="$WORK/registry.txt"
KEY="${RATCHET_KEY:-}"
EPHEMERAL=0
APPROVER="ratchet-operator"
while [ $# -gt 0 ]; do
  case "$1" in
    --key)
      KEY="$2"
      shift 2
      ;;
    --experiment-ephemeral-key)
      EPHEMERAL=1
      shift
      ;;
    *)
      echo "usage: sh tools/ratchet-loop.sh --key <keyfile> | --experiment-ephemeral-key" >&2
      exit 2
      ;;
  esac
done
CORDON=./build/cordon

say() { echo "$@" | tee -a "$LOG"; }

: > "$LOG"
say "RATCHET LOOP START $(date -u +%FT%TZ)"
say "corpus: $DATA  frozen eval: $EVAL  epsilon: $EPSILON  gate metric: packed int4 CPAK heldout (evalproto-1)"

# ---- tools -------------------------------------------------------------
[ -x "$CORDON" ] || { say "BUILD MISSING: run sh bootstrap/build.sh first"; exit 1; }

# Promotion key: external custody by default. An ephemeral scratch
# key is allowed only with an explicit opt-in and is labelled
# NON-PRODUCTION so this loop cannot self-authorise a real promotion.
if [ "$EPHEMERAL" = 1 ]; then
  KEY="$WORK/experiment-ephemeral.key"
  if [ ! -f "$KEY" ]; then
    head -c 24 /dev/urandom | od -A n -t x1 | tr -d ' \n' > "$KEY"
    chmod 600 "$KEY" 2>/dev/null || true
  fi
  APPROVER="experiment-ephemeral-operator"
  say "NON-PRODUCTION: --experiment-ephemeral-key created a scratch key; this loop cannot authorise a real promotion"
elif [ -z "$KEY" ] || [ ! -f "$KEY" ]; then
  say "RATCHET REFUSED: promotion requires an external key (--key <file> or RATCHET_KEY). Pass --experiment-ephemeral-key only for a labelled non-production experiment."
  exit 1
fi

"$CORDON" build runtime/tensor.cor runtime/lm.cor runtime/packed.cor core/memory.cor core/contracts.cor tools/pack.cor -o "$WORK/pack" >> "$LOG" 2>&1 \
  || { say "PACK TOOL BUILD FAILED"; exit 1; }
"$CORDON" build runtime/tensor.cor runtime/lm.cor tools/govern.cor -o "$WORK/govern" >> "$LOG" 2>&1 \
  || { say "GOVERN TOOL BUILD FAILED"; exit 1; }

# pack_score <cmodel> <cpak> -> echoes the packed heldout, or empty
pack_score() {
  "$WORK/pack" --ckpt "$1" --out "$2" --bits 4 --eval "$EVAL" 2>/dev/null \
    | awk '/packed heldout, measured on the packed bytes:/{print $NF}'
}

promote_signed() { # name — promote an already-proposed entry, verified
  # govern v3 promote REQUIRES the frozen corpus (--data): promotion
  # re-measures the exact artifact. (First run of this loop omitted
  # it and every promotion was BLOCKED while the log claimed
  # success — the assertion below exists so that can never happen
  # silently again.)
  if ! "$WORK/govern" promote --registry "$REG" --name "$1" --data "$EVAL" --approve-by "$APPROVER" --key "$KEY" >> "$LOG" 2>&1; then
    say "PROMOTE FAILED for $1 (govern refused) — loop stops"
    exit 1
  fi
  if ! grep -q "PROMOTE name=$1 " "$REG"; then
    say "PROMOTE UNVERIFIED for $1 (no signed record in registry) — loop stops"
    exit 1
  fi
}

promote() { # name ckpt — propose, then signed promote
  "$WORK/govern" propose --registry "$REG" --name "$1" --ckpt "$2" --data "$EVAL" >> "$LOG" 2>&1
  promote_signed "$1"
}

# ---- generation 0 ------------------------------------------------------
GEN0="$WORK/gen0.cmodel"
GEN0P="$WORK/gen0.cpak"
if [ ! -f "$GEN0" ]; then
  say "GEN 0: training (width 64, 300 steps, f32, curriculum)"
  "$CORDON" train "$DECL" --data "$DATA" --steps 300 \
    --out "$GEN0" --binary 1 --f32 1 >> "$LOG" 2>&1 \
    || { say "GEN 0 TRAINING FAILED"; exit 1; }
fi
PREV_SCORE=$(pack_score "$GEN0" "$GEN0P")
[ -n "$PREV_SCORE" ] || { say "GEN 0 PACK/EVAL FAILED"; exit 1; }
GEN0_BYTES=$(wc -c < "$GEN0P")
say "GEN 0: packed int4 artifact $GEN0P ($GEN0_BYTES bytes) frozen packed heldout $PREV_SCORE"
promote gen0 "$GEN0"
say "GEN 0: PROMOTED (founding generation, signed govern record)"
cp "$GEN0" "$WORK/current.cmodel"
cp "$GEN0P" "$WORK/current.cpak"
TEACHER="$GEN0"
ACCEPTED=0

# ---- generations 1..3: distil narrower, pack, gate, promote/reject -----
for SPEC in "1 48" "2 36" "3 28"; do
  GEN=$(echo $SPEC | awk '{print $1}')
  WIDTH=$(echo $SPEC | awk '{print $2}')
  STUDENT="$WORK/gen${GEN}.cmodel"
  SPAK="$WORK/gen${GEN}.cpak"
  say "GEN $GEN: distilling current (gen $ACCEPTED) -> width $WIDTH (200 steps)"
  "$CORDON" distil "$DECL" --teacher "$TEACHER" --data "$DATA" \
    --steps 200 --width "$WIDTH" --out "$STUDENT" \
    --eval "$EVAL" --epsilon "$EPSILON" >> "$LOG" 2>&1 \
    || { say "GEN $GEN: DISTIL RUN FAILED — loop stops, current stays gen $ACCEPTED"; exit 1; }
  DVERDICT=$(grep "ESSENCE PROOF:" "$LOG" | tail -1)
  say "GEN $GEN distil verdict: $DVERDICT"
  SCORE=$(pack_score "$STUDENT" "$SPAK")
  [ -n "$SCORE" ] || { say "GEN $GEN: PACK/EVAL FAILED — loop stops, current stays gen $ACCEPTED"; exit 1; }
  BYTES=$(wc -c < "$SPAK")
  # Register the proposal for every generation, accepted or not:
  # the signed lineage shows what was offered to the gate.
  "$WORK/govern" propose --registry "$REG" --name "gen$GEN" --ckpt "$STUDENT" --data "$EVAL" >> "$LOG" 2>&1
  VERDICT=$(awk -v s="$SCORE" -v r="$PREV_SCORE" -v e="$EPSILON" \
    'BEGIN{ printf "%s", (s <= r + e) ? "PASS" : "FAIL" }')
  say "GEN $GEN: packed int4 artifact $SPAK ($BYTES bytes) frozen packed heldout $SCORE (previous promoted $PREV_SCORE, limit $(awk -v r="$PREV_SCORE" -v e="$EPSILON" 'BEGIN{printf "%.6f", r+e}')) -> GATE $VERDICT"
  if [ "$VERDICT" != "PASS" ]; then
    say "GEN $GEN: REJECTED by the gate — no promotion; lineage stays at gen $ACCEPTED (rollback semantic: current never moved)"
    say "RATCHET STOP: generation $GEN could not shrink within epsilon; last promoted generation is $ACCEPTED"
    break
  fi
  promote_signed "gen$GEN"
  say "GEN $GEN: PROMOTED (signed govern record, verified in registry)"
  cp "$STUDENT" "$WORK/current.cmodel"
  cp "$SPAK" "$WORK/current.cpak"
  TEACHER="$STUDENT"
  PREV_SCORE="$SCORE"
  ACCEPTED="$GEN"
done

say "RATCHET LOOP COMPLETE: last promoted generation = gen $ACCEPTED (packed heldout $PREV_SCORE)"
"$WORK/govern" verify --registry "$REG" --key "$KEY" 2>&1 | tee -a "$LOG"
say "registry anchor: $("$WORK/govern" anchor --registry "$REG" 2>/dev/null | tail -1)"
