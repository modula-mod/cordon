#!/bin/bash
# CBC three-arm experiment runner v2 (docs/CBC.md).
# Corrections (Andrei, 2026-12-26 20:13): ONE tokenizer frozen across
# all arms (learned once from the full library, loaded via
# --merges-from); actual probe exposure measured per arm and logged;
# held-out paraphrase pairs (true vs digit-perturbed, template in no
# corpus) separate wording memory from fact knowledge.
# Arms: A = full 59.1 MB library, B = random 5.91 MB subset,
# C = 5.91 MB battery (+ Reserve Cell). Identical declaration, seed,
# steps, batch — only the data differs.
set -u
ROOT=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
cd "$ROOT"
mkdir -p /tmp/arms
RES=/tmp/arms/results.txt
: > "$RES"
{
    echo "CORPUS MEMBERSHIP (probe lines present verbatim in corpus; membership is not confirmed training exposure):"
    echo "  A library:  kept 200/200, dropped 200/200"
    echo "  B random:   kept 17/200,  dropped 15/200"
    echo "  C battery:  kept 200/200, dropped 0/200"
    echo "TOKENIZER: frozen, learned once from the full library (tokref),"
    echo "  loaded into every arm via --merges-from."
} >> "$RES"
if [ ! -f /tmp/arms/tokref.cmodel ]; then
    ./build/cordon train examples/lm_arms.cor \
        --data datasets/prepared/real-library.txt \
        --steps 0 --out /tmp/arms/tokref.cmodel --binary 1 --f32 1 \
        > /tmp/arms/tokref.log 2>&1
fi
echo "tokref ready $(date -u +%H:%M:%S)" >> "$RES"
# Protocol measurement: frozen evalproto-1 corpus. A real gate
# verdict is recorded only when FROZEN_REFERENCE is set; otherwise
# the score is measured and labelled, never auto-passed with a
# dummy reference of 99.
protocol_score() {
    local ckpt="$1" tag="$3"
    if [ -n "${FROZEN_REFERENCE:-}" ]; then
        if ! ./build/cordon gate --ckpt "$ckpt" --data datasets/eval/heldout.txt \
            --reference "$FROZEN_REFERENCE" --epsilon 0.10 > /tmp/arms/gate-protocol.log 2>&1; then
            echo "$tag GATE FAIL" >> "$RES"
            cat /tmp/arms/gate-protocol.log >> "$RES"
            return 1
        fi
        grep 'GATE score' /tmp/arms/gate-protocol.log | sed "s/^/$tag /" >> "$RES"
        grep 'GATE VERDICT' /tmp/arms/gate-protocol.log | sed "s/^/$tag /" >> "$RES"
    else
        local score
        score=$(./build/cordon gate --ckpt "$ckpt" --data datasets/eval/heldout.txt \
            --reference 0 --epsilon 100 | awk '/GATE score/{print $3}')
        if [ -z "$score" ]; then
            echo "$tag PROTOCOL SCORE FAILED" >> "$RES"
            return 1
        fi
        echo "$tag protocol evalproto-1 score $score (no FROZEN_REFERENCE; score recorded, not a pass/fail gate)" >> "$RES"
    fi
}
# Research probes are never protocol measurements.
research_score() {
    ./build/cordon gate --ckpt "$1" --data "$2" \
        --reference 0 --epsilon 100 --research 2>/dev/null \
        | grep 'GATE score' | sed "s/^/$3 research /" >> "$RES"
}
run_arm() {
    local arm="$1" data="$2"
    echo "=== ARM $arm data=$data $(date -u +%H:%M:%S) ===" >> "$RES"
    local t0=$SECONDS
    ./build/cordon train examples/lm_arms.cor --data "$data" \
        --steps 400 --out /tmp/arms/$arm.cmodel --binary 1 --f32 1 \
        --merges-from /tmp/arms/tokref.cmodel \
        > /tmp/arms/$arm-train.log 2>&1
    local rc=$?
    echo "train_rc=$rc wall_s=$((SECONDS - t0))" >> "$RES"
    if [ $rc -ne 0 ]; then
        echo "ARM $arm TRAIN FAILED" >> "$RES"
        tail -3 /tmp/arms/$arm-train.log >> "$RES"
        return
    fi
    protocol_score /tmp/arms/$arm.cmodel datasets/eval/heldout.txt frozen
    research_score /tmp/arms/$arm.cmodel /tmp/probe-kept.txt probe_kept
    research_score /tmp/arms/$arm.cmodel /tmp/probe-dropped.txt probe_dropped
    research_score /tmp/arms/$arm.cmodel /tmp/para-kept-true.txt para_kept_true
    research_score /tmp/arms/$arm.cmodel /tmp/para-kept-false.txt para_kept_false
    research_score /tmp/arms/$arm.cmodel /tmp/para-dropped-true.txt para_dropped_true
    research_score /tmp/arms/$arm.cmodel /tmp/para-dropped-false.txt para_dropped_false
    /tmp/genquality --ckpt /tmp/arms/$arm.cmodel \
        --vocab-data datasets/prepared/real-library.txt \
        > /tmp/arms/$arm-genqual.log 2>&1
    grep -E 'BATTERY TOTAL|real-word' /tmp/arms/$arm-genqual.log \
        | sed 's/^/genqual /' >> "$RES"
    echo "=== ARM $arm DONE $(date -u +%H:%M:%S) ===" >> "$RES"
}
run_arm A datasets/prepared/real-library.txt
run_arm B /tmp/random90.txt
run_arm C /tmp/battery90r.txt
echo "ALL ARMS DONE" >> "$RES"
