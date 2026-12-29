# Cordon One V1 — Continuation Plan (Corpus V2)

Status: READY TO FIRE when the current run completes step 131,072 and its
final checkpoint verifies. Prepared 2026-12-29 under MISSION — CORDON
REFINEMENT 01 (Model Quality phase). This plan continues the SAME lineage.
It does not restart, fork, or replace the model.

## 1. Where the current run ends (measured, 2026-12-29)

- Lineage: 19,692,080 params, BPE-768, checkpoints every 8,192 steps in
  `checkpoints/v1/sNNNNN` (SHA256SUMS + `verified` marker + cursor.txt),
  `checkpoints/v1/last` pointer updated atomically after a cold verify
  (`build/v1-train verify <step>` runs inside the save path).
- Sustained rate on the Phase 3 binary (measured 13:14–13:16 GMT from log
  step deltas): 448 steps / 129 s = 3.47 steps/s; 97,357 tokens / 129 s =
  ~755 tok/s sustained (the log's `tok_s` field is a cumulative lineage
  average and reads ~448 — do not use it as the current rate).
- Tokens per step: ~217 (20,342,975 tokens at step 93,568).
- LR schedule in `one/v1/train.cor` (`v1_lr`): warmup 128 steps to 1.8e-4,
  then `3e-5 + 7.5e-5 * (1 + cos(pi * (step-128) / 130944))` — at step
  131,072 the LR reaches its 3.0e-5 floor. The schedule is spent; a
  continuation must declare a new segment schedule (below).
- Hard limits currently compiled into `train.cor`: run target must be
  `<= 131072`; shard identities are pinned by hash (`v1_controls_sha()`,
  `v1_extra_sha()`); the sampler opens `runs/cds/prose-v1.cds` +
  `runs/cds/controls.cds` (+ library via the corpus path). A continuation
  therefore requires a declaration revision, not a command-line change.
- Strict eval at s81920 (served): neural 0/50, neural-think 1/50,
  tool-assisted 18/50, Model-01 reference 8/50. Per-checkpoint scoring
  automation (Phase: extra mile) keeps the ledger in
  `docs/v1/MEASUREMENTS.md` current for later checkpoints.

## 2. The V2 corpus (built and staged, see docs/datasets/corpus-v2.md)

Staged at `/root/cordon-data-v2/` on the VPS; binaries recorded by hash in
the corpus-v2 doc (repo convention: manifests in git, binaries staged).

| Shard | Tokens | sha256 (prefix) |
|---|---:|---|
| library.cds (existing) | 49,563,683 | 69726887… |
| prose-v1.cds (existing) | 3,875,514 | (existing pin) |
| controls.cds (existing) | 394,231 | (existing pin) |
| dialogue-v2.cds (new) | 5,750,479 | b5e502d1… |
| reasoning-v2.cds (new) | 541,742 | 6c63cb0c… |
| code-v2.cds (new) | 3,143,605 | 36ab6146… |
| synth-v2.cds (new) | 1,509,040 | 66170f70… |

Unique total: 64.78M tokens. Draw schedule per pass (~71.5M draws):
existing books+prose replayed as the majority (74.8% of draws);
dialogue x1.5; controls x3; synth x3; code capped at ~0.9M draws/pass
(rest is headroom). Dialogue+instruction+reasoning share of draws: 20.8%
(was <8%). Supervised (x3) shards must cycle blocks without replacement
per pass. All new shards use the identical BPE-768 tokenizer binding
(merges sha256 0fda5a1b…) and the V1 block constructions; synth-v2 uses
the controls format (`User:`/`Assistant:`, `<|think|>` rationales, 224
cap, EOS, prompt-masked) and passed a zero-overlap proof against the
strict eval prompts and both frozen corpora (8-gram/13-gram checks,
`tools/corpus-v2/overlap.py`).

## 3. Declaration changes required (one/v1/train.cor successor revision)

1. Run limit: raise the compiled cap for the continuation segment
   (target step below); keep the `m01_require` guard shape.
2. Shard set: add dialogue-v2, reasoning-v2, code-v2, synth-v2 with
   pinned hashes alongside the existing pins; extend the block-verify
   step to the new shards.
3. Sampler: implement the draw schedule of section 2 (repetition
   factors per shard; without-replacement cycling for supervised
   shards). Dialogue consumes through the existing W=128 window sampler
   like library prose; no new special tokens (the tokenizer has no turn
   marker; controls surface forms are reused as-is).
4. LR segment: re-warm over 256 steps to a continuation peak of 8e-5,
   cosine-decay to a 2e-5 floor across the segment. Rationale: this is a
   continuation of a converged-schedule run, not a fresh start — the
   original peak (1.8e-4) risks disrupting the trained weights; 8e-5 is
   high enough to move behaviour on the new data share, low enough to
   protect the replay majority's knowledge. The floor stays above the
   old 3e-5 endpoint region so late-segment steps still learn.
5. Lineage continuity: keep `v1_run_id()` and the cursor parent-hash
   chain unchanged; the first continuation checkpoint's cursor must
   chain to s131072's manifest hash. If any of these cannot be preserved
   exactly, STOP and report — do not silently start a new lineage.

## 4. Segment size (measured maths)

- Segment length: 262,144 steps (lineage total 393,216).
- Tokens: 262,144 x ~217 ≈ 56.9M tokens ≈ 0.8 of a full v2 draw pass —
  the supervised shards (x3 schedule) are seen ~2.4 times, books ~0.75
  of a pass. This is deliberate: the new-data share is front-loaded
  relative to replay.
- Wall time at the measured 3.47 steps/s: ~21 hours.
- Checkpoints: every 8,192 steps = 32 checkpoints, each hash-verified by
  the existing save path. No save-at-end-only operation anywhere
  (Andrei's standing rule).

## 5. Eval gates per checkpoint (automatic, no manual step)

For EVERY verified continuation checkpoint, the scoring automation
records in the MEASUREMENTS.md ledger: step, model sha256, neural /
neural-think / tool-assisted strict scores, and the fixed-prompt
unedited samples file (`docs/v1/evidence/samples-sNNNNN.txt`).
Additionally:

- FIRST continuation checkpoint (s139264) gets the full treatment
  BEFORE any preview promotion decision: scores + samples + ledger row
  + an explicit comparison against s131072's row, reported to the main
  chat.
- Regression rule: if a checkpoint's tool-assisted score regresses vs
  s131072, or its neural samples show a new degenerate failure (e.g.
  empty output on all prompts), the preview keeps serving the previous
  checkpoint and the regression is reported plainly. Training itself
  continues (a single checkpoint's dip is data, not a stop condition);
  two consecutive regressions trigger a report to Andrei via the main
  chat before any further promotion.

## 6. Preview promotion rule

The preview serves the newest verified checkpoint that (a) has a
complete ledger row (scores + samples), and (b) does not regress
tool-assisted vs the currently served checkpoint. Promotion uses the
documented refresh procedure (docs/v1/PREVIEW-REFRESH.md). The panel's
trend display labels SERVED vs LATEST SCORED distinctly.

## 7. Launch checklist (fire within minutes of run completion)

1. Confirm the trainer process has exited at step 131,072 (log tail:
   final TRAIN line + no live PID).
2. Verify s131072: SHA256SUMS check, `verified` marker, cursor fields
   (step=131072, parent hash), `build/v1-train verify 131072` cold pass.
3. Score s131072 (strict eval + samples + ledger row) — this is the
   continuation's baseline row.
4. Stage the v2 shards from /root/cordon-data-v2/ into the trainer's
   runs/cds/ path under their v2 names (never overwrite the v1 shards;
   the v1 pins stay valid for rollback).
5. Apply the declaration revision (section 3) in the branch, build the
   trainer binary with the Phase 3 flags (OMP settings are runtime;
   keep `-ffp-contract=off` stance and the parallel kernels as merged),
   run the branch's product + integrity suites (expect 26/26 and 46/46)
   and the compiler fixpoint check before launch.
6. Resume: launch with the same flock discipline, OMP_NUM_THREADS=8,
   OMP_WAIT_POLICY=PASSIVE, target step 393,216, stdout to a new log in
   /workspace/cordon-one-v1-evidence/ (name it training-v2.log).
7. Confirm the first TRAIN lines advance from step 131,072 with the
   re-warmed LR, then confirm s139264 lands, verifies, and receives the
   full first-checkpoint treatment (section 5) before any promotion.
8. Rollback at any point before step 7 completes: the v1 binary +
   s131072 checkpoint resume the old declaration unchanged; nothing in
   steps 4–6 mutates v1 artifacts.

## 8. What this plan does not do

- No architecture change (the 100M declaration stays calibration-only).
- No new tokenizer, no new special tokens.
- No change to the strict eval or the frozen corpora.
- No claim is made in advance about score movement: the v2 mix is a
  hypothesis with prior A/B support (2026-12-27: heldout 6.44→4.80 with
  synthetic vs 8.34 without), and the ledger will show what it actually
  does, checkpoint by checkpoint, in the model's own words.
