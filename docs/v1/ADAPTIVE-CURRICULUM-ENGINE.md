# The Adaptive Curriculum Engine (ACE) — design and first proof

Status: built 2026-12-29, at Andrei's order ("do it in Cordon" — Matei's
compute-poor strategy, approved 21:25). ACE is the strategy's centrepiece:
the piece that had to exist **before** the second training run, so the
run is steered by measured weakness instead of hope.

The compute-poor doctrine, in one paragraph: with little compute, the
scarcest resource is verified signal. So the examiner is built before
the model is trained; the curriculum is generated, not scraped, and every
example is mechanically verified; knowledge lives outside the weights;
a rented teacher's traces are admitted only through mechanical
verification; and training proceeds in short, gated bursts whose mix is
regenerated from the model's measured weaknesses. ACE is the machine
that runs that loop.

## Components (all under `tools/ace/`)

| Piece | File | Language |
|---|---|---|
| Stress/probe generator | `ace_gen.py` | Python (instrument layer, certgen precedent) |
| Contamination diff | `ace_diff.py` | Python |
| Weakness profiler + mix planner | `ace_profile.py` | Python |
| Teacher-trace pipeline | `ace_teach.py` | Python |
| Model tool: probe + burst | `ace_model.cor` | **Cordon** (toolchain engine) |
| Loop driver | `ace_loop.py` | Python orchestration |

The model-facing work (greedy probing, burst training, checkpoint
freezing) is Cordon, built on the same engine files as the diagnosis and
gate tools. The orchestration layer is Python, following the
certification tools' precedent (ADR-004 category, disclosed here).

### 1. Weakness profiler (`ace_profile.py`)

Consumes a probe score TSV from `ace_model.cor probe` and produces, per
family: accuracy per difficulty level, overall accuracy, and the
**ability edge** — the highest level at which accuracy is still ≥ 0.80
with all lower levels also ≥ 0.80. The level above the edge is where the
family breaks. The profiler also emits the mix plan: per-family weight
= 0.15 + weakness (mean shortfall across levels), so weak families
dominate the next mix while strong families keep a retention floor;
per-level shares concentrate at the edge — 50% at the edge level, 30%
one above (stretch), 20% spread below (retention). A family failing
level 1 trains at levels 1–2; a family at edge 5 trains mostly at 5.

### 2. Stress generator (`ace_gen.py`)

Eight arithmetic families — the four the diagnosis convicted (division,
remainder, fee, discount) plus add, subtract, multiply, compose — each
on a five-level difficulty ladder (operand magnitude, trace step count,
distractor load, composition depth). Surfaces are ACE-original word
forms (tanks, volumes, rope pieces, crates, ferry, gallery, sale, stock,
ledger, silo, shelves, stall, crew, hire). The bare direct form
("What is A + B?") is **not** used: it is a gate-set shape (see the
diff, below).

Every item carries a closed-form params record and is verified by an
independent path before admission:
- closed-form recompute of the expected answer from params;
- an audit of every explicit equation in the trace;
- the no-leak rule: the answer may be *derived* (RHS of an equation,
  long-division step machinery, final sentence) but never *given* before
  derivation; the V1 factorisation-identity shape ("n = d * q + r") is
  rejected outright.
Traces compute in the house style (long division, partial products,
decomposition) — they never state the result before deriving it.
Output is the house V2Item TSV, loadable by the gate tool's loader;
provenance rides in the params field (`;src=ace_gen;ver=ace-1.0.0`).

### 3. Contamination discipline (`ace_diff.py`) — absolute

No ACE batch trains until it passes the diff against the sealed
material: the V2 gate sets (probe200/var200/abst100) and the three
sealed certification forms (1,700 items). Two checks:
- **structure-id collision** — a candidate structure id equal to any
  sealed structure id invalidates the batch;
- **shape collision** — question shapes are abstracted (digits → `#`,
  harvested name tokens → `@`, punctuation stripped) and compared; the
  same shape in different numbers/names is the same shape.
Plus value-disjointness: a loop iteration's training mix and its probe
set must share no (kind, params) pair (the generator enforces this via
`--exclude`; the diff verifies it).

The diff earned its keep on its first run: ACE's original "direct"
shapes collided with gate-set shapes 34 times ("What is 909 - 809?" is
a sealed gate shape wearing different numbers). The direct shapes were
removed from the generator; the re-run diff is clean (below).

### 4. Loop driver (`ace_loop.py`)

State: `<workdir>/ace_state.json` (lineage chain with manifest hashes
and parents, quarantine record, iteration history). One iteration:

1. generate fresh probes (seeded per iteration; never trained on,
   never reused across iterations);
2. probe the lineage head;
3. profile → mix plan;
4. generate the mix (value-disjoint from the probes) + admitted
   teacher items;
5. contamination diff — a collision aborts the iteration;
6. one bounded burst from the head checkpoint (the burst tool reads
   the head read-only, freezes a new checkpoint elsewhere);
7. probe the burst checkpoint on the same fresh probes;
8. **lineage decision** — the burst advances the canonical lineage
   only if no family regresses past its floor (drop > 0.10, or a
   family at ≥ 0.50 falling below 0.50) and the overall drop is
   ≤ 0.05. Otherwise the burst checkpoint moves to `quarantine/`
   with the reason recorded. Rejected candidates never become the
   parent of the next generation (Lineage Doctrine, 2026-12-29).

The burst (`ace_model.cor burst`) uses the gate run's stabilised
configuration: gradient accumulation 16 (8 micro-batches × 2 lanes,
scale 0.0625), LR ≤ 2e-4 enforced in code, 10-step warmup, durable
freeze (tmp dir → manifest → `verified` = sha256(manifest) → atomic
rename → cold reload + finite-loss check), cursor recording the
parent manifest hash and the mix hash.

### 5. Verified teacher traces (`ace_teach.py`)

The rented-teacher pipeline. Candidates arrive as JSONL
{family, question, trace, answer, params}; admission requires ALL of:
closed-form recompute == claimed answer; every explicit equation in
the trace recomputes; ≥ 1 auditable equation (the trace computes);
no-leak; no factorisation identity; the trace's last number is the
answer and its final sentence states it. There is no bypass flag.
Admitted items are converted to V2Item TSV with provenance **in the
data format**: `;src=teacher-matei;verified=ace_teach-1.0;date=2026-12-29`.

First slice (this build): 32 candidates authored by Matei (the
building agent) across the gate's weakest families — division,
remainder, fee, discount — in a chunking style distinct from the
generator's long division. **Yield: 32 generated, 32 admitted,
0 rejected.** A separate labelled negative-fixture set (8 traces with
planted defects: wrong product, wrong claimed answer, answer-first
leak, factorisation identity, unsupported jump, contradictory
conclusion, inexact division, announced remainder) was run through
the same pipeline: **8 generated, 0 admitted, 8 rejected**, each for
the intended reason (see `tools/ace/teacher_negative_report.txt`).
The bouncer is proven in both directions; the honest reading of the
32/32 is that a careful teacher passes — the fixtures prove a sloppy
one would not.

## Proof of loop (first iteration, calibration scale)

Setup: lineage initialised at the V2 gate run's final checkpoint
(s2400, manifest `40ba5809…`), consumed **read-only** — the burst
trained a copy; the gate track's files and lineage were never written.
One iteration: 240 fresh probes (6 per family-level), a mix of 512
planned items (475 generated + 32 teacher admitted), one burst of 240
steps at LR 1e-4.

## Proof of loop (first iteration, calibration scale) — results

Setup: lineage initialised at the V2 gate run's final checkpoint
(s2400, manifest `40ba5809…`), consumed **read-only** — the burst
trained a copy; the gate track's files and lineage were never written.
One iteration: 240 fresh probes (6 per family-level), a mix of 512
planned items (475 generated + 32 teacher admitted), one burst of 240
steps at LR 1e-4.

Executed end-to-end on 2026-12-29: probes → profile → mix (475
generated + 32 teacher = 507 admitted, 0 verifier rejections) →
contamination diff (507 candidates + 240 probes vs 1,700 sealed items)
→ burst (240 steps, batch 16, 376,243 tokens) → verified checkpoint
(manifest `f7d360c8…`, cold-reload loss 0.0792) → re-probe → verdict.

**The contamination gate fired for real on the first attempt.** The
initial mix contained one teacher item phrased in the bare direct form
("What is 793 / 13?"), whose abstracted shape exists in the sealed gate
sets. The diff aborted the iteration before any training. The item was
rephrased to an ACE-original word form, re-verified through the teacher
pipeline (32/32), re-diffed clean, and the iteration restarted. The
discipline is not decorative: it caught its own builder's data.

**Pre-burst profile (the gate checkpoint on ACE probes):** overall
2/240 (0.83%). Per family: multiply 0.033, remainder 0.033, every other
family 0.000 — at every level, including L1. Raw outputs are
format-correct but wrong (bare answers with wrong values; one fee item
produced a wrong-family trace ritual containing `2 * 2 = 8`). On
genuinely novel surfaces the gate model shows essentially no
transferable arithmetic — ACE's independent instrument agrees with the
gate's own verdict (gate FAILED: fit 20.0%, variations 14.5%;
`docs/v1/V2-CURRICULUM-GATE.md`). The mix responded to the profile:
with all families at the floor, mass sat at L1 (the edge when nothing
is passed) with L2 stretch, weighted slightly toward the weakest
families (fee/discount/division/compose ≈ 67 items vs add ≈ 54).

**Post-burst measurement (same probes):** overall 2/240 (0.83%).

| family | pre | post |
|---|---|---|
| add | 0.000 | 0.000 |
| subtract | 0.000 | 0.033 |
| multiply | 0.033 | 0.033 |
| division | 0.000 | 0.000 |
| remainder | 0.033 | 0.000 |
| fee | 0.000 | 0.000 |
| discount | 0.000 | 0.000 |
| compose | 0.000 | 0.000 |

**Verdict: lineage ADVANCED** (no family crossed a quarantine floor —
floors bind drops from competence, and there was no competence to lose;
overall movement 0.000). The honest reading: **the loop's mechanics are
proven end-to-end; the learning effect of this burst is nil.** Burst
training loss fell 1.53 → 0.20 — the model *fitted* the 507-item mix
and generalised none of it to fresh probes. That is the V1 disease (fit
without operation-learning) reproduced at calibration scale and caught
by ACE's own measurement, which is what the instrument is for. Per
Andrei's decision of 2026-12-29 21:54, the response is not bigger
bursts of the same: it is the atomic-operations curriculum (place
value, carrying, borrowing, comparison, chaining — one operation at a
time, difficulty rising only after generalisation to unseen operands),
for which ACE's ladder, profiler and lineage discipline are the
delivery vehicle; exact arithmetic remains available through AKI
execution in the product meanwhile.

Run record: `/root/cordon-ace/runs/ace/` (`ace_state.json`,
`iter-001/{probes.tsv, scores-pre.tsv, scores-post.tsv,
profile-pre.json, profile-post.json, plan-pre.json, mix.tsv, burst/}`).

Next ACE development, in priority order: (1) the atomic-operations
family set per the 21:54 decision; (2) `.cds` compilation of mixes
(Pandora Train) once the curriculum stabilises; (3) larger probe counts
per cell when a family first lifts off the floor, so movement becomes
statistically visible.

## Integration note for Phase B

Phase B (docs/v1/V2-BEST-MODEL-BUILD.md) drives ACE as follows:
`ace_loop.py init --src <gate-verified checkpoint>` once the gate
verdict lands, then `iterate` per burst with the build's step/LR
budget. ACE's probes are steering instruments only — promotion
decisions remain with the sealed gate sets and certification forms,
never with ACE probe scores. ACE v1 covers the eight arithmetic
families; logic/code/fact families (at or near ceiling in the
diagnosis, and covered by the v2 curriculum) are profiler-compatible
but have no ACE generator yet — a named extension, not a silent gap.

## What ACE is not

Not a trainer of record (the gate/best-model runs own their runs),
not an evaluator of record (sealed sets arbitrate), and not autonomy:
the loop proposes bursts; governance (human + govern tooling) disposes.
