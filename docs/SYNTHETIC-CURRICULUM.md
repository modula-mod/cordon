# Pandora Enhancement 7 — Verified Synthetic Curriculum

**Status: dataset, generator and integrity proof COMPLETE. The
A/B training comparison did NOT complete — blocked by the
environment (four VM restarts, ~5–9% CPU share, and measured
trainer/checkpoint overheads), not by the design. No battery
scores are claimed. A restart-hardened finisher (`finish2.sh`)
is in the tree and relaunches with one command — see Results.**

## What was built

`tools/synthcurriculum.cor` — a Cordon generator whose every
example is correct *by construction*:

- **Word meanings (1,813 examples)** — copied verbatim from CAP
  Knowledge Atom records. The atom store was rebuilt from source
  with `tools/atoms.cor` (`datasets/websters-1913.txt`, Project
  Gutenberg #29765): 102,751 atoms, 18,980,337 bytes — byte-size
  identical to the canonical v3 store. 57,220 atoms passed the
  learnability filter (single lowercase term 3–10 chars, meaning
  25–220 printable-ASCII chars); 700 were taken in deterministic
  shuffled order and emitted in statement, Q/A, and noun-Q/A
  forms. Provenance records the atom id (e.g.
  `w1913:912606:unfool`) for every example.
- **Digit arithmetic (1,000)** — 2–3 digit add/sub, multiplication,
  halves; every result computed in the generator, in both
  statement+Q/A and continuation forms.
- **Word arithmetic, continuation form (400)** — battery operand
  pairs excluded by construction (add 2+2 / 4+5, make 3+3 / 7+2,
  sub 10−4 / 9−3, halves of 10 and 8).
- **Colour facts (300)** — 12 fixed facts (lemon:yellow,
  grass:green, snow:white, coal:black, tomato:red, carrot:orange,
  chocolate:brown, plum:purple, sea:blue, …) × 25 template
  emissions.
- **Capitals (700)** — 35 fixed country:capital facts × 20.
- **Digit comparison (250)** — computed bigger/smaller.
- **Instruction following (250)** — say-the-word (atom terms),
  answer-with-the-word (novel words), repeat-after-me (novel
  phrases).

Total: **4,713 examples, 381,481 bytes**, sha256
`9ee2817ccc08ae04f3f13494a6de7ef7aa365485924a6603704024f5dc31ee75`.
Dataset: `work/synthetic.txt`; full per-example provenance:
`work/provenance.log`.

## Integrity (the point of the exercise)

- The genqual-1 and genqual-2 batteries were treated as frozen
  instruments. The generator embeds all 32 battery prompts and a
  30-fragment list **as an exclusion list only**; every emitted
  block is string-checked against them (0 blocks dropped — the
  templates are disjoint by construction).
- An independent shell check (`check_overlap.sh`) re-extracts the
  32 prompts verbatim from `tools/genquality.cor` and greps the
  synthetic file case-insensitively, plus 26 fragments:
  **overlap hits: 0 — PASS.**
- No LLM-generated text anywhere: answers are atom text
  (verbatim), arithmetic results (computed), or fixed fact-table
  entries (template logic).

## Experiment design

Arms protocol, identical conditions: declaration
`examples/lm_arms.cor` (~1.0M params, vocab 768, 4 layers, width
128, tied), seed 777, f32, binary checkpoints. One tokeniser
learned from the union corpus and frozen into both runs via
`--merges-from` (sampled tokeniser, `--tok-sample 200000` — the
exact learner was OOM-killed under VM-wide memory contention;
the tokeniser is identical for A and B, so the comparison is
unaffected).

- **A** = `datasets/prepared/curriculum.txt` alone (4,500 examples,
  425,416 B)
- **B** = curriculum + synthetic (806,898 B union)

Both scored on genqual battery 1 (`genquality --battery 1`
default path) and on the frozen held-out (`cordon gate`,
evalproto-1) for regression.

**Step-count / declaration deviations, stated plainly:** the
arms-declaration runs proved impossible on this VM (measured
below), so the probe was redesigned around a smaller declaration,
`examples/lm_synth.cor` (vocab 768 — same frozen tokeniser —
3 layers, width 64, tied, ~0.2M params, seq 48, batch 8), used
identically for A and B, at 200–400 steps, seed 777. Even that
did not complete; see Results.

## Results

**No A/B result exists. The data hypothesis is untested, not
falsified.** Four training attempts were defeated in one night:

1. **VM restarts** killed all processes at ~23:38, ~02:03,
   ~04:01 and ~07:28 (2026-12-26/27). The 07:28 restart killed
   the 400-step probe's model A at ≥1,289 CPU-seconds consumed,
   before its first (end-of-run) checkpoint.
2. **CPU starvation**: the cell provides ~1.5 shared CPUs for
   the whole agent fleet; a trainer typically received 5–9% of
   one core (≈35% only briefly after a restart).
3. **Measured trainer throughput** (this is a finding, not a
   complaint):
   - ~2–6 CPU-seconds per step for the toy `lm_synth`
     declaration (batch 8 × seq 48, width 64, tape-autograd f32);
     the arms declaration is worse — a single 30-step chunk did
     not finish in 51 minutes.
   - Fixed overhead per invocation is dominated by parsing the
     **21.5 MB TEXT checkpoint** (`lm_load_any`): a `gate` call
     on `work/tokref.cmodel` burned 24.8 CPU-s in 55 s without
     finishing; a 2-step train on a 20 KB corpus — and even on
     an EMPTY corpus — exceeded 100 s wall the same way. Every
     train/gate/genquality call pays this. (tokref was saved in
     text format; a binary checkpoint would cut it sharply.)
   - Identical behaviour from a stage-2-compiled toolchain
     (stage 2 built in-tree during the night): the cost is a
     property of the trainer program, not of the bootstrap
     stage that compiled it.
4. Estimated cost of the designed comparison here: ~1,000+
   CPU-seconds per model before evals — hours of wall per model
   at observed shares, across multiple restart windows.

**Relaunch (one command, restart-hardened, idempotent):**
`cd ~/workspace/synth-curriculum && setsid nohup bash finish2.sh > work/finish2.log 2>&1 < /dev/null &`
— trains A then B in 100-step chunks with `--resume` between
chunks (a restart costs at most one chunk), evaluates each
model on completion, appends scores to `work/final-results.txt`.
Currently set to 200 steps/model; raise the two `200`s in its
`train_to` calls for the 400-step version. On the VPS or any
quiet core it should finish in well under an hour.

**Analysis (priors, clearly labelled — NOT results):** format
mismatch is unlikely to bind (synthetic examples use the
curriculum's own Q/A surface forms). At ~0.2M params and
≤200 steps the probe could only detect a large, fast effect —
the 12 colour and 35 capital facts are memorisable even at
this scale; dictionary meanings are the least likely to move.
If the finisher is run at 200 steps and returns 0/16 vs 0/16,
read it as undertraining (200 × 384 ≈ 77K tokens < half an
epoch of B), not as evidence against the data; 400 steps is
the minimum readable configuration. The night's deeper,
measured finding is infrastructural: **at current trainer
throughput and text-checkpoint overheads, capability
experiments on this VM are compute-starved before they are
data-starved** — binary checkpoints and the core-speed track
matter as much as more data.

## Files

- `tools/synthcurriculum.cor` — the generator
- `work/synthetic.txt` — the synthetic dataset (4,713 examples)
- `work/provenance.log` — per-example provenance
- `work/atoms.txt`, `work/atoms-card.txt` — rebuilt CAP atom store
- `work/union.txt` — arm B corpus (curriculum + synthetic)
- `work/tokref.cmodel` — shared frozen tokeniser (+ `.prov`)
- `examples/lm_synth.cor` — the probe declaration
- `check_overlap.sh` — independent overlap checker
- `finish2.sh` — restart-hardened A/B driver (relaunch above);
  scores land in `work/final-results.txt`
- `run-final.sh`, `run-chunked.sh`, `run-probe.sh` — earlier
  drivers, superseded by `finish2.sh`
- `work/experiment*.log`, `work/train*.log` — run logs of the
  killed attempts

No push performed, per instructions.
