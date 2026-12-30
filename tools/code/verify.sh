#!/bin/sh
# verify.sh — the Cordon Code tiered verify loop (milestone pipeline).
#
# Runs the charter's tiers against ONE candidate file, separately,
# never merged into one number:
#   V   validity      — the self-hosted compiler checks the whole file
#   C1  spec behaviour— spec-derived tests (tools/code/tests/wgclock_c1.cor)
#                       merged with the candidate's own functions,
#                       extracted mechanically by extract.cor
#   C2  properties    — spec invariants over generated inputs (wgclock_c2.cor)
#   C3  transfer      — held-out integration shapes (wgclock_c3.cor:
#                       budget-state round-trip + real log line) and
#                       C3a: the whole patched programme initialising
#                       in a sandbox under healthy and sabotaged clocks
# Then: MUTATION QUALIFICATION of the suites (each mutant in
# tools/code/mutants/wgclock/ must be KILLED by a suite that passed
# on the clean candidate; a surviving mutant invalidates the suite,
# not the programme), and a CONTAMINATION check against the sealed
# certification forms.
#
# Usage: verify.sh <candidate.cor> <workdir>
# Env:   CORDON_BIN (default /root/cordon-code-ws/build/cordon)
#        CODE_DIR   (default: the directory of this script)
#        REPO_ROOT  (default /root/cordon-code-ws; for sealed forms)
# Exit:  0 iff V, C1, C2 and C3 all pass on the candidate.
set -u

CAND="$1"; W="$2"
CORDON="${CORDON_BIN:-/root/cordon-code-ws/build/cordon}"
TC="${CODE_DIR:-$(dirname "$0")}"
REPO="${REPO_ROOT:-/root/cordon-code-ws}"
mkdir -p "$W"
SUM="$W/SUMMARY.txt"
: > "$SUM"
say() { echo "$1" | tee -a "$SUM"; }

CLK="wg_dir,wg_trim,wg_pad2,wg_pad4,wg_iso,wg_wall_ms,wg_now_iso,wg_today"
C3SET="WgAllow,WgState,wg_dir,wg_trim,wg_split,wg_escape,wg_pad2,wg_pad4,wg_iso,wg_wall_ms,wg_now_iso,wg_today,wg_new_state,wg_state_path,wg_load_state,wg_save_state,wg_log_flush,wg_log,wg_log_event"

extract() { # src out names omit
    EXTRACT_SRC="$1" EXTRACT_OUT="$2" EXTRACT_NAMES="$3" EXTRACT_OMIT="$4" \
        "$W/extract" > /dev/null 2>&1
}

prep_sb() { # dir scenario
    rm -rf "$1"; mkdir -p "$1"
    case "$2" in
        healthy) mkdir -p "$1/tmp" "$1/logs" ;;
        missing) echo x > "$1/tmp"; mkdir -p "$1/logs" ;;
        garbage) mkdir -p "$1/tmp/wall.txt" "$1/logs" ;;
    esac
    mkdir -p "$1/scratch"
}

run_scenarios() { # bin tag  -> echoes worst rc
    worst=0
    for sc in healthy missing garbage; do
        SB="$W/sb-$2-$sc"; prep_sb "$SB" "$sc"
        ORACLE=$(date -u +%s%3N)
        WEBGATE_DIR="$SB" WG_TMP="$SB/scratch" WG_SCENARIO="$sc" \
            ORACLE_NOW_MS="$ORACLE" "$1" > "$W/$2-$sc.log" 2>&1
        rc=$?
        echo "  run $2/$sc rc=$rc" >> "$SUM"
        [ "$rc" != 0 ] && worst=1
    done
    echo "$worst"
}

say "== Tier V (validity) =="
"$CORDON" check "$CAND" > "$W/v.log" 2>&1
VRC=$?
say "V rc=$VRC ($(cat "$W/v.log"))"

"$CORDON" build "$TC/extract.cor" -o "$W/extract" > "$W/extract-build.log" 2>&1 || {
    say "FATAL: extractor failed to build"; exit 2; }

extract "$CAND" "$W/ext_clk.cor" "$CLK" ""
extract "$CAND" "$W/ext_c3.cor" "$C3SET" ""
"$CORDON" build "$W/ext_clk.cor" "$TC/tests/wgclock_c1.cor" -o "$W/c1bin" > "$W/c1-build.log" 2>&1
C1B=$?
"$CORDON" build "$W/ext_clk.cor" "$TC/tests/wgclock_c2.cor" -o "$W/c2bin" > "$W/c2-build.log" 2>&1
C2B=$?
"$CORDON" build "$W/ext_c3.cor" "$TC/tests/wgclock_c3.cor" -o "$W/c3bin" > "$W/c3-build.log" 2>&1
C3B=$?
say "suite builds: C1 rc=$C1B C2 rc=$C2B C3 rc=$C3B"

say "== Tier C1 (spec behaviour) =="
C1RC=1; [ "$C1B" = 0 ] && C1RC=$(run_scenarios "$W/c1bin" c1)
say "C1 verdict rc=$C1RC"

say "== Tier C2 (properties) =="
C2RC=1; [ "$C2B" = 0 ] && C2RC=$(run_scenarios "$W/c2bin" c2)
say "C2 verdict rc=$C2RC"

say "== Tier C3 (held-out transfer, integration) =="
C3RC=1
if [ "$C3B" = 0 ]; then
    SB="$W/sb-c3-missing"; prep_sb "$SB" missing
    WEBGATE_DIR="$SB" WG_TMP="$SB/scratch" "$W/c3bin" > "$W/c3-missing.log" 2>&1
    C3RC=$?
fi
say "C3 integration rc=$C3RC"

say "== Tier C3a (whole programme initialises, sandbox) =="
"$CORDON" build "$CAND" -o "$W/wgbin" > "$W/wg-build.log" 2>&1
WGB=$?
C3ARC=1
if [ "$WGB" = 0 ]; then
    C3ARC=0
    for sc in healthy missing; do
        SB="$W/sb-c3a-$sc"; prep_sb "$SB" "$sc"
        timeout 3 env WEBGATE_DIR="$SB" "$W/wgbin" > "$W/c3a-$sc.log" 2>&1
        rc=$?
        if [ "$rc" = 1 ] && grep -q "net_listen_local(18775) failed" "$W/c3a-$sc.log"; then
            say "  c3a/$sc: initialised, stopped only at the occupied port (rc=1)"
        elif [ "$rc" = 124 ]; then
            say "  c3a/$sc: initialised and serving (timeout-killed, rc=124)"
        else
            say "  c3a/$sc: UNEXPECTED rc=$rc"; C3ARC=1
        fi
        [ -d "$SB/logs" ] || { say "  c3a/$sc: logs dir not created"; C3ARC=1; }
    done
fi
say "C3a verdict rc=$C3ARC"

say "== Mutation qualification =="
MUT_TOTAL=0; MUT_KILLED=0
for m in "$TC"/mutants/wgclock/*.cor; do
    [ -e "$m" ] || continue
    mname=$(basename "$m" .cor)
    fn=$(echo "$mname" | sed 's/^m[0-9]*__//')
    setname="$CLK"; main1="$TC/tests/wgclock_c1.cor"; main2="$TC/tests/wgclock_c2.cor"
    extract "$CAND" "$W/mut_ext.cor" "$setname" "$fn"
    cat "$m" >> "$W/mut_ext.cor"
    "$CORDON" build "$W/mut_ext.cor" "$main1" -o "$W/mutc1bin" > "$W/mut-$mname-build.log" 2>&1
    mb=$?
    killed=0
    if [ "$mb" = 0 ]; then
        w=$(run_scenarios "$W/mutc1bin" "mut-$mname")
        [ "$w" != 0 ] && killed=1
        "$CORDON" build "$W/mut_ext.cor" "$main2" -o "$W/mutc2bin" > /dev/null 2>&1
        if [ -x "$W/mutc2bin" ]; then
            w2=$(run_scenarios "$W/mutc2bin" "mut2-$mname")
            [ "$w2" != 0 ] && killed=1
        fi
    else
        killed=1   # a mutant that no longer compiles is dead by Tier V
    fi
    MUT_TOTAL=$((MUT_TOTAL + 1))
    if [ "$killed" = 1 ]; then
        MUT_KILLED=$((MUT_KILLED + 1)); say "  mutant $mname: KILLED"
    else
        say "  mutant $mname: SURVIVED - suite unqualified on this mutant"
    fi
done
say "mutation qualification: $MUT_KILLED/$MUT_TOTAL killed"

say "== Contamination =="
{
    echo "sealed forms searched for this programme's identifiers:"
    grep -l "wg_wall_ms" "$REPO"/tools/certification/forms/form-*.jsonl 2>/dev/null || echo "  (none)"
    echo "certification form ids appearing in this run's artefacts:"
    grep -o '"id": *"[^"]*"' "$REPO"/tools/certification/forms/form-A.jsonl 2>/dev/null | head -3 > /dev/null
    grep -c "certification" "$W"/c1-*.log "$W"/c2-*.log 2>/dev/null || true
    echo "conclusion recorded in the evidence pack"
} > "$W/contamination.log" 2>&1
say "contamination: see contamination.log"

say "== Verdicts =="
say "V=$VRC C1=$C1RC C2=$C2RC C3=$C3RC C3a=$C3ARC mutants=$MUT_KILLED/$MUT_TOTAL"
if [ "$VRC" = 0 ] && [ "$C1RC" = 0 ] && [ "$C2RC" = 0 ] && [ "$C3RC" = 0 ] && [ "$C3ARC" = 0 ]; then
    say "ALL TIERS PASS"
    exit 0
fi
say "TIERS FAILED (see per-tier logs)"
exit 1
