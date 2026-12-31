# Ratchet Guardian — design and registered tolerances

Density Engines Programme, Engine 1 (§8 of DENSITY-ENGINES-PROGRAMME.md).
Written and committed BEFORE the first Guardian run. The tolerances below
are registered here and are not tuned after results are seen; changing
them requires a new committed revision of this document, made before the
run it would affect, with the reason stated.

## Purpose

The Guardian is the programme's "won't lose anything" enforcer. Every
other engine's output is a CANDIDATE until the Guardian accepts it.
Candidates never overwrite the accepted artefact: acceptance moves a
pointer; rejection leaves it standing. Rollback is therefore structural,
not a procedure.

## Registered evaluation harness (pinned)

All evaluations run against the candidate and the current accepted
artefact on the same harness, same step, same procedure:

- Battery: `/root/qa-eval-s90163/build/v1-eval 90163`, run in a frozen
  checkpoint workspace built by the measure_pack freeze procedure
  (candidate `model.cinf` + source `m.cinf`/`v.cinf`/`cursor.txt` +
  SHA256SUMS + verified marker). Score of record: the `SCORE neural`
  line (strict 50-item battery, neural-only).
- Held-out loss: `/root/borncomp/build/bc-train probe`, held-out NLL per
  chunk on the registered held-out set. Mode `f32` over a base dir
  holding `s90163/model.cinf` for CINF-form artefacts; mode `bc` over a
  base dir holding `s90163/weights.bcq` for born-compressed artefacts
  (the estate's own measurement route for the served INT8 artefact).
- Samples: `/root/qa-eval-s90163/build/v1-sampler 90163` in the frozen
  workspace; output captured verbatim into the acceptance/rejection
  record. Samples are evidence, not a score.
- Hashing: sha256 over the artefact file bytes (stored form) and over
  the evaluated `model.cinf` where one exists.

## Registered tolerances (acceptance rule)

A candidate is ACCEPTED only if ALL of the following hold, measured
against the CURRENT ACCEPTED artefact (never against FP32 directly,
except at genesis):

1. Battery non-inferior: candidate `SCORE neural` >= accepted
   artefact's `SCORE neural` on the same harness.
2. Held-out loss: candidate NLL - accepted NLL <= **+0.05** per chunk.
3. Samples present: the sampler produced output for the candidate and
   it is recorded unedited in the record.
4. Accounting complete: stored bytes are the artefact file's true size
   (all metadata inside the file is counted by construction); counts
   per programme §2 are stated in the submission manifest (unique /
   stored / resident / generated), and the claim type is declared:
   (a) LOSSLESS or (b) CAPABILITY-PRESERVING. A (a) claim additionally
   requires the decoded bytes to hash identically to the claimed
   source artefact.

Otherwise the candidate is REJECTED, the rejection and its numbers are
recorded, and the accepted artefact stands.

Genesis: the FP32 master (s90163, model.cinf sha256
6cbe9fc77761bfa2002a0d80649eb5395a6734fc6af6ab2dbecca6569384fe38) is
registered as accepted artefact #0 by direct measurement on the pinned
harness; every later candidate is judged against its predecessor in the
acceptance chain.

Known resolution limit, stated in every record: the battery baseline
is 1/50, so battery non-inferiority is a coarse behavioural check; the
loss tolerance (+0.05) is the sensitive instrument. Neither certifies
what it cannot measure.

## Submission interface (for the other six engines)

An engine submits a directory containing `candidate.txt`, one
`key=value` per line:

```
id=<unique candidate id>
engine=<entropy|dictionary|factorisation|sparsity|generation|virtual-parameters|quantisation-curve|guardian-selftest>
claim=a|b
stored_path=<absolute path of the artefact file whose bytes are counted>
eval_cinf=<absolute path of the decoded model.cinf to evaluate> (CINF-form artefacts)
probe_mode=f32|bc
probe_base=<base dir for bc-train probe: holds s90163/model.cinf (f32) or s90163/weights.bcq (bc)>
source_sha256=<sha256 of the artefact this candidate claims to revive> (claim a only)
unique_params=19692080
stored_params=<n>
resident_params=<n or ->
generated_params=<n or 0>
notes=<free text, one line>
```

Submission is by running:

```
guardian submit <candidate_dir>
```

The Guardian evaluates, writes `record-<id>.txt` (acceptance or
rejection, with all measured numbers and the verbatim samples) into its
state dir, appends one line to the ledger
(`docs/v1/DENSITY-LEDGER.md`, mirrored in the state dir), and on
acceptance only, advances the accepted-artefact pointer. The submitter
reads the verdict from the record file and the ledger; a number not in
the ledger does not exist for showcase purposes (programme G-D7).

## Ledger format

One line per registration/submission, pipe-separated:

```
date | id | engine | claim | stored_bytes | params_per_byte | battery_neural | heldout_nll | loss_delta_vs_accepted | verdict | parent_id
```

Densities are stored density (unique params / true stored bytes)
unless the line's notes name a resident or generated figure, which is
then reported as a second labelled number, never merged (programme §2).

## Revision 2 — the broadened bar (registered 2026-12-31 01:29 GMT)

By Andrei's mission "Pandora Adaptive: Precision by Importance", the
evidence set every Guardian judgement rests on is broadened. From this
revision onward, every candidate's record carries:

1. actual file bytes (true stored size, metadata counted),
2. params/byte (stored density; resident/generated counts separate),
3. held-out loss (pinned probe),
4. strict battery (pinned v1-eval, SCORE neural),
5. **output agreement with FP32** — token-level agreement on held-out
   generations, as the Adaptive programme (branch `density/adaptive`)
   defines it,
6. **unfamiliar-question correctness** — on the Adaptive programme's
   frozen probe set,
7. **latency** — sampler wall-clock under `/usr/bin/time -v`,
8. **peak RAM** — sampler maximum resident set size, same instrument.

Andrei's words, registered: "Passing a 1/50 battery alone is not
enough to establish capability retention."

**Tolerances and ratchet mechanics are UNCHANGED** (battery
non-inferiority + loss delta <= +0.05 + samples present, judged against
the last accepted artefact). The broadened fields are evidence beside
the verdict: fields 7–8 are measured by the Guardian itself from this
revision; fields 5–6 are recorded as `PENDING-ADAPTIVE-INSTRUMENT`
until the Adaptive programme pins their definitions, after which the
Guardian adopts them as pinned (a further revision of this document,
committed before the first run that uses them). A feeder programme may
supply fields 5–6 in the submission manifest (`output_agreement=`,
`unfamiliar_correctness=`), in which case they are recorded as
feeder-measured evidence with their source in the manifest notes.
No acceptance in this programme has ever rested, or will rest, on a
PENDING field.
