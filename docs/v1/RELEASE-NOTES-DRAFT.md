# Cordon One — Release Notes (DRAFT)

**Status: DRAFT — not a release.** Every number below is marked PENDING
until the release measurement pack (`tools/release/measure_pack.py`) fills
it from a run against the actual candidate checkpoint. The publish
decision is Andrei's; this draft exists so that decision is the only
step left when the candidate is ready.

- Candidate: **PENDING** (atomic-programme ladder output, or the V1
  fallback checkpoint s90163)
- Checkpoint manifest sha256: **PENDING**
- Serving artefact: `weights.bcq` (int8), **PENDING** bytes, sha256
  **PENDING**

## What Cordon One is

A 19,692,080-parameter language model designed, trained and served
entirely inside the Cordon programme: its own compiler and training
engine (written in Cordon, self-hosted), its own BPE-768 tokeniser, its
own data pipeline. No imported weights, no distilled teacher weights in
the artefact, no third-party model anywhere in the lineage. It runs on
ordinary hardware — the development instance serves from a corner of a
single VPS beside production services.

## The fraction

| | Cordon One | Qwen3-32B (base) | DeepSeek-V3 |
|---|---|---|---|
| Parameters | 19.69M | 32B (~1,625×) | 671B (~34,000×) |
| Training tokens | **PENDING** | 36T (family) | 14.8T |
| Serving weights | **PENDING** (int8) | GBs | 100s of GB |
| GSM8K | not yet run | 93.40 | 89.3 |

The claim of this programme is never raw parity. It is score per
parameter, per training token, per serving byte — with every result,
including failures, published beside the numbers that produced it.

## What it measurably does (pack-measured, PENDING)

- Strict battery, neural-only: **PENDING** /50
- Strict battery, neural-think: **PENDING** /50
- Strict battery, tool-assisted (AKI execution): **PENDING** /50
- Atomic operations mastered (per-operation, unseen operands, with
  phrasing and retention checks): **PENDING**
- Abstention behaviour: **PENDING**
- Compression: FP32 **PENDING** B -> int8 artefact **PENDING** B;
  paired compression-regression delta: **PENDING** (the contract is no
  regression; the pack prints the delta either way)
- Serving RAM (servegen load path, peak RSS): **PENDING**

Verbatim samples from the artefact itself are filed with the pack
output (`samples-bcq.txt`), unedited.

## What it measurably does NOT do — stated plainly

- **It is not a general assistant.** Free-form chat quality is weak;
  the served V1 checkpoint scores 1/50 neural-only on the programme's
  strict battery. Expect terse, often wrong free-form answers.
- **The broad V2 curriculum gate FAILED** (2026-12-29): fit 20.0%
  against a 95% bar, fresh variations 14.5% with six zero families,
  abstention 65% against a 90% bar. The model learned the *format* of
  reasoning traces without reliably learning the atomic arithmetic
  inside them (`8 * 42 = 328`). That failure is the reason the current
  programme teaches operations one at a time; it is recorded in full in
  `docs/v1/V2-CURRICULUM-GATE.md`.
- **Arithmetic competence is narrow and per-operation.** As of this
  draft, place value level 1 is the only operation with demonstrated
  unseen-operand generalisation (54/60), and it does **not** yet
  survive unfamiliar phrasing (6/60 on the phrasing probe) — its
  checkpoint is EXPERIMENTAL, not advanced. Carrying, borrowing and
  chaining are unproven until their micro-gates say otherwise.
- **It invents plausible values when a premise is missing** in a
  measurable fraction of cases; abstention is a known, open failure
  mode, not a solved one.
- **No public benchmark (GSM8K / MMLU) has been run.** The first public
  number is Rung 2 of the Fraction Plan and comes after the gate and
  certification, in that order.

## Provenance

- Trained from scratch on licence-clean data only: public domain /
  CC0 / CC-BY sources, recorded in the corpus manifests. Simple English
  Wikipedia is quarantined by policy and is not in the training data.
- The frozen evaluation corpora (*The Time Machine*, *A Christmas
  Carol*) were never trained on and are excluded from retrieval too.
- Certification readiness: the mandatory structure diff between the
  candidate's training material and the sealed certification forms is
  scripted (`tools/release/cert_diff.py`) and has been run against the
  atomic programme's material: **CLEAN** (1,762 candidate items vs 252
  distinct sealed shapes, 2026-12-29). Certification itself has **not**
  been attempted on any candidate yet.

## Verification status

**PENDING** — the release is the artefact plus its scoreboard row
(score - parameters - training tokens - serving memory - verification
status). Until the row is filled by the pack and the candidate verdict
is recorded, this model is unpublished and these notes are a draft.
