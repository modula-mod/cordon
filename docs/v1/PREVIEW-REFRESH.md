# Cordon One preview: live training panel, checkpoint eval automation, refresh procedure

Mission: CORDON REFINEMENT 01, Model Quality phase (2026-12-29). All app
implementation is Cordon (`.cor`); the only Python is the preview proxy shim,
which is infra glue, named as such here and in its header.

## Live training panel

The workspace page (`one/v1/view.cor`) contains a training panel that polls
`GET /training-status.json` every 15 s. That endpoint is served by the proxy
shim (`cordon_proxy.py`, infra glue), which reads — read-only — the trainer
log (`/workspace/cordon-one-v1-evidence/training.log`) and the trainer
checkpoint store, plus the score ledger TSV. The JSON computation is cached
for 5 s so polling cannot hammer the log.

Panel fields: current step labelled IN PROGRESS; sustained tok/s computed
from token deltas over a measured wall-clock window between proxy samples
(≥20 s apart) — the log's own `tok_s` field is a cumulative lineage average
and is never shown as the current rate; the last ~20 loss points; the latest
verified checkpoint; ETA to step 131072 from the measured rate; and the
score trend (below). SERVED and LATEST SCORED are labelled distinctly: a
scored checkpoint is never implied to be served.

## Score ledger — which record is canonical

`docs/v1/MEASUREMENTS.md` is the **canonical human record**. Its companion
`docs/v1/evidence/scores-ledger.tsv` is the machine-readable ledger the
panel and the refresh script read; it is generated/appended by the eval
automation and must agree with MEASUREMENTS.md. Columns: step, neural,
neural-think, tool-assisted (workspace mode), Model-01 assisted reference,
model SHA-256 (first line of the checkpoint's `SHA256SUMS.txt`).

## Eval automation (score every checkpoint)

`tools/eval-watcher.sh`, run as the systemd service
`cordon-eval-watcher.service` (niced, CPUQuota 200%, MemoryMax 3G; each eval
itself runs under `modula-agent-run`). Every 120 s it scans the trainer
checkpoint store read-only for verified checkpoints at step ≥ 81920 with no
ledger row, and scores them **strictly sequentially**: it holds an flock;
if an eval is already running it logs `SKIP` and retries next poll rather
than queueing. Per checkpoint it: verifies `sha256sum -c`, runs the branch
strict eval (`tests/v1_eval.cor` build, dev battery only — no sealed
material), runs the fixed-prompt sampler, appends the ledger row, and
writes the verbatim samples + item/score logs into `docs/v1/evidence/`.
It never promotes the preview and never writes to the trainer's dirs.

## Fixed prompt set (verbatim samples)

Same prompts, same settings every checkpoint — greedy decoding
(`one_greedy_gen`), max_new = 128 tokens, stop_on_nl = false, prompt format
`User: <prompt>\nAssistant: ` (plus `<|think|>` for neural-think). Samples
are committed verbatim to `docs/v1/evidence/samples-sNNNNN.txt` — no
cleaning, no cherry-picking.

1. Hello, how are you today?
2. What is the capital of France?
3. Write a one-sentence summary of why the sky is blue.
4. Continue this dialogue: Ana: I lost my keys. Ben:
5. A shop sells pencils for 3 coins each. How much do 7 pencils cost? Explain briefly.
6. In Cordon, how do you define a function that adds two numbers?
7. Tell me a short story about a robot learning to paint.

## Refresh procedure

`tools/preview-refresh.sh <step>`:

1. Requires the candidate checkpoint to be verified (`verified` marker +
   `sha256sum -c` clean) in the trainer store.
2. Requires a ledger score row for the candidate **and** for the currently
   served checkpoint; refuses if the candidate's tool-assisted score
   regresses vs the served one.
3. Copies the checkpoint into the preview store (`/srv/cordon-one/checkpoints/v1/`)
   and re-verifies checksums there.
4. Updates the served step in `cordon-one.service` (ExecStart argument and
   description), `daemon-reload`, restarts **only** `cordon-one.service`.
5. Verifies the service is active and the proxy answers; on failure it
   restores the previous served step and restarts (rollback).

The trainer (PID-recorded V1 job, target step 131072) is never signalled,
stopped, restarted or written to by any of this.
