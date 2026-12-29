# Baseline lineage record — durable checkpoint s73728

Recorded 2026-12-29 for MISSION — CORDON REFINEMENT 01, Phase 2.
This file records which figures are a durable, committed checkpoint and
which are only in-progress counters from the still-running training job.
It does not replace MEASUREMENTS.md (measurements and provenance) or
LINEAGE.md (ADR-004 and bootstrap lineage).

## Committed checkpoint: s73728 (verified 2026-12-29)

Checkpoint directory: checkpoints/v1/s73728

| Field | Value |
|---|---:|
| Step | 73,728 |
| Additional processed tokens | 16,037,901 |
| Supervised sequences including prompts | 4,143,117 |
| Total positions contributing to loss | 13,344,570 |
| Checkpoint manifest SHA-256 (SHA256SUMS.txt) | c85b6ac7d6224e5c587ef4946be39cbf0cf91f3e1012e9ee307499cd027eee3a |

These figures are the verified durable checkpoint figures. They match
MEASUREMENTS.md and the on-disk cursor.txt for s73728, re-verified
2026-12-29. All four checkpoint entries passed sha256sum verification
(see MEASUREMENTS.md).

An earlier informal figure of 16.72M additional tokens was incorrect and
does not describe this checkpoint; the verified figure is 16,037,901
additional processed tokens at step 73,728.

## In-progress counters (NOT a checkpoint)

The V1 training job was still running when this record was made. At
11:22 GMT on 2026-12-29 its live counters stood at:

| Field | Value |
|---|---:|
| Step (in progress) | 78,784 |
| Processed tokens (in progress) | 17,134,603 |

These are in-progress counters only. They are not a saved, verified or
committed checkpoint, and must not be cited as checkpoint figures.
The next durable save was due at step 81,920. Only a successful save
plus cold verification advances the durable checkpoint pointer
(see MEASUREMENTS.md).
