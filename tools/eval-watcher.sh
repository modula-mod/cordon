#!/bin/bash
# Cordon One strict-eval watcher (see docs/v1/PREVIEW-REFRESH.md).
# Polls the trainer's checkpoint store READ-ONLY every 120s. For every new
# verified checkpoint at step >= 81920 that has no ledger row, it runs the
# branch strict eval (tests/v1_eval.cor build) and the fixed-prompt sampler
# in a scratch home, sequentially, niced, under modula-agent-run. If an eval
# is already running (lock held) it logs SKIP and retries next poll - it
# never queues a storm. Results append to the ledger TSV (machine-readable
# companion; docs/v1/MEASUREMENTS.md is the canonical human record) and the
# verbatim samples file. It NEVER promotes the preview and NEVER writes to
# the trainer's directories.
set -uo pipefail
STORE=/workspace/cordon-one-v1/checkpoints/v1
HOME_DIR=/root/cordon-eval-auto
LEDGER=/srv/cordon-one/docs/v1/evidence/scores-ledger.tsv
EVID=/srv/cordon-one/docs/v1/evidence
LOG=$HOME_DIR/watcher.log
MIN_STEP=81920
mkdir -p "$HOME_DIR/checkpoints/v1" "$HOME_DIR/out"
# modula-agent-run needs a user bus; inside a system service there is none,
# so fall back to a plain niced run (the unit's MemoryMax/CPUQuota still bound it).
run_agent() {
  if [ -n "${XDG_RUNTIME_DIR:-}" ] && [ -S "${XDG_RUNTIME_DIR}/bus" ]; then
    nice -n 10 modula-agent-run "$@"
  else
    nice -n 10 "$@"
  fi
}
exec 9>"$HOME_DIR/eval.lock"
while true; do
  for d in "$STORE"/s*/; do
    step=$(basename "$d" | sed 's/^s//')
    case "$step" in *[!0-9]*|'') continue;; esac
    [ "$step" -ge "$MIN_STEP" ] || continue
    [ -f "$d/verified" ] || continue
    awk -F'\t' -v s="$step" '$1==s{f=1} END{exit !f}' "$LEDGER" && continue
    if ! flock -n 9; then
      echo "$(date -u +%FT%TZ) SKIP s$step - eval already running" >> "$LOG"
      continue
    fi
    echo "$(date -u +%FT%TZ) EVAL s$step start" >> "$LOG"
    rm -rf "$HOME_DIR/checkpoints/v1/s$step"
    cp -a "$d" "$HOME_DIR/checkpoints/v1/s$step"
    (cd "$HOME_DIR/checkpoints/v1/s$step" && sha256sum -c SHA256SUMS.txt >/dev/null) || { echo "$(date -u +%FT%TZ) s$step checksum FAIL" >> "$LOG"; flock -u 9; continue; }
    (cd "$HOME_DIR" && run_agent ./build/v1-eval "$step" > "out/items-s$step.log" 2> "out/scores-s$step.log")
    (cd "$HOME_DIR" && run_agent ./build/v1-sampler "$step" > "out/samples-body-s$step.txt" 2>&1)
    N=$(sed -n 's/SCORE neural \([0-9]*\)\/50.*/\1/p' "$HOME_DIR/out/scores-s$step.log")
    T=$(sed -n 's/SCORE neural-think \([0-9]*\)\/50.*/\1/p' "$HOME_DIR/out/scores-s$step.log")
    A=$(sed -n 's/SCORE workspace \([0-9]*\)\/50.*/\1/p' "$HOME_DIR/out/scores-s$step.log")
    R=$(sed -n 's/SCORE model01-assisted \([0-9]*\)\/50.*/\1/p' "$HOME_DIR/out/scores-s$step.log")
    SHA=$(head -1 "$HOME_DIR/checkpoints/v1/s$step/SHA256SUMS.txt" | awk '{print $1}')
    if [ -n "$N" ] && [ -n "$A" ]; then
      printf '%s\t%s\t%s\t%s\t%s\t%s\n' "$step" "$N" "$T" "$A" "$R" "$SHA" >> "$LEDGER"
      { echo "Cordon One fixed-prompt samples - VERBATIM, unedited, no cherry-picking"
        echo "checkpoint: s$step (verified)"
        echo "model_sha256: $SHA"
        echo "settings: greedy decoding (one_greedy_gen), max_new=128 tokens, stop_on_nl=false, prompt format 'User: <prompt>\\nAssistant: ' (+ '<|think|>' for neural-think)"
        echo ""
        cat "$HOME_DIR/out/samples-body-s$step.txt"
      } > "$EVID/samples-s$step.txt"
      cp "$HOME_DIR/out/items-s$step.log" "$EVID/eval-s$step-items.log"
      cp "$HOME_DIR/out/scores-s$step.log" "$EVID/eval-s$step-scores.log"
      echo "$(date -u +%FT%TZ) EVAL s$step done neural=$N think=$T assisted=$A ref=$R" >> "$LOG"
    else
      echo "$(date -u +%FT%TZ) EVAL s$step FAILED to parse scores" >> "$LOG"
    fi
    flock -u 9
  done
  sleep 120
done
