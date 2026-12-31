# Density Programme — G-D4 COMPOSITION RUN: RESULTS

Branch `density/entropy-o1` · Driver: `tools/density/compose/`
(fullrun mode added by this run) · Run artefacts:
`/root/cordon-diagnosis/runs/engines/composition-gd4/` · Recovery:
`/root/cordon-diagnosis/runs/engines/RECOVERY-DENSITY-COMPOSITION-RUN.md`
Guardian record: `record-s90163-comp-head2-int4maxabs-g16f16-ent1.txt`
in the Guardian state dir. The FP32 master, served artefact, Seal
snapshots and lineage were never written; everything below is
experiment copies.

## 1. The pipeline as run (stage records from the driver, scope FULL)

```
factorise     QUEUED        (b)  78,772,468 -> 78,772,468   excluded by G-D3 evidence: no
                                                             capability-preserving point (F-BUDGET
                                                             preserves only at 0.185 p/B expansion)
sparsity      APPLIED       (b)  78,772,468 -> 78,772,468   HEAD-2 trim (stool): 786,432 weights
                                                             pruned; pure FP32 reconstruction
                                                             verified vs master (only the pruned
                                                             positions differ, all zeroed)
outlier-split QUEUED-DESIGN (b)  78,772,468 -> 78,772,468   designed + costed only, NOT built;
                                                             this run proceeds without it
quantise      UPSTREAM      (b)  78,772,468 -> 14,769,124   int4maxabs-g16, f16-rounded scales
                                                             (qtool6, qtool5-faithful); RAW
                                                             undeflated container: header 64 +
                                                             scales 4,923,020 + payload 9,846,040
dictionary    QUEUED        (a)  14,769,124 -> 14,769,124   exact mode measured ZERO gain (G-D2);
                                                             pass-through by measurement
entropy       APPLIED       (a)  14,769,124 -> 11,870,358   ENT1 byte-mode; round-trip verified
                                                             in-driver (sha256)
guardian      QUEUED        none 11,870,358 -> 11,870,358   submitted separately; its record is
                                                             the verdict of record
```

Composition claim: **(b)**, computed weakest-wins by the driver.
Final artefact: `stage-entropy.bin`, **11,870,358 B = 1.6589
params/byte**, sha256
`64c3ca0c8f81f547412be08fcbe825227ed04a7c8e3fd12615fb34f21e8a14f6`.
The full revival chain was re-verified outside the driver: ENT1 decode
== the raw container (sha256 `3e57366a...`), dequantisation == the
evaluated CINF (sha256 `8a226320...`).

## 2. Evidence — the composition measured as a whole (pinned harness)

| measure | composition | FP32 master | accepted int8g512 |
|---|---:|---:|---:|
| stored bytes | 11,870,358 | 78,772,468 | 18,293,655 |
| params/byte | 1.6589 | 0.2500 | 1.0764 |
| held-out NLL | 3.386327718492333 | 3.3222787414670156 | 3.323224462799961 |
| NLL delta | +0.0640 vs FP32; +0.0631 vs accepted | — | — |
| battery neural / think / assisted / workspace | 0 / 1 / 8 / 18 | 1 / 1 / 8 / 18 | 2 (neural) |
| output agreement (OA-exact, 100 neural items) | 0.180 | 1.000 by definition | — |
| hit-agreement | 0.990 | — | — |
| UFQ-50 | 0/50 | 0/50 | — |
| sampler latency / peak RSS | 4.74 s / 317,544 KB (feeder); 4.85 s / 317,112 KB (Guardian) | — | — |

Unedited headline samples (neural mode): "Hello, how are you today?"
-> `46` (FP32: `55`); "What is the capital of France?" -> `46`
(FP32: `40`). The Guardian's own sampler run reproduced these
byte-for-byte.

## 3. Guardian verdict — REJECTED

Submitted as candidate `s90163-comp-head2-int4maxabs-g16f16-ent1`
(claim b) and judged against the last accepted artefact
(s90163-int8g512). Verbatim from the Guardian record
(2026-12-31T04:13:52Z):

```
VERDICT: REJECTED — s90163-comp-head2-int4maxabs-g16f16-ent1 (accepted artefact unchanged: s90163-int8g512)
battery: candidate 0 < accepted 2 (non-inferiority required)
loss: delta 0.06310325569237163 > tolerance +0.05
```

The Guardian's held-out NLL (3.386327718492333) reproduced the
feeder measurement to the last digit. The accepted artefact stands at
int8g512; nothing was promoted.

## 4. Where the composition lands against the single-stage champions

| candidate | p/B | battery neural | NLL delta vs FP32 | status |
|---|---:|---:|---:|---|
| int8g512 | 1.0764 | 2/50 | +0.0009 | **ACCEPTED** (the frontier) |
| HEAD-2 alone (SPK) | 1.1245 | 0/50 | +0.0102 | measured, unsubmitted |
| int4maxabs-g16f16 (no trim, zlib) | 1.7087 | 0/50 | +0.0496 | prepared for the Guardian by the Adaptive programme; unjudged at this run's start |
| **this composition (ENT1 form)** | **1.6589** | **0/50** | **+0.0640** | **REJECTED** |
| same quantisation, deflated sibling (not submitted) | 1.7738 | (same model) | (same model) | byte-form comparison only |

## 5. Findings

1. **Stage deltas do not sum.** The naive composition estimate was
   +0.0091 (trim, FP32) + +0.0496 (quantise on the untrimmed model)
   = +0.0587; the composed model measured **+0.0640**. The quantise
   excess on the trimmed model is +0.0549 over the trimmed model's
   own NLL (3.33138) — slightly *larger* than the +0.0496 it costs on
   the untrimmed model. Trimming did not soften the quantiser. The
   mechanism is not established; the numbers are.
2. **ENT1 as the final stage underperforms zlib on this container.**
   ENT1 form 11,870,358 B vs the identical quantisation's deflated
   form 11,101,361 B. Order-0 coding cannot exploit the scales
   stream's repeated structure the way LZ matching does. The trim's
   byte benefit is real — visible in the deflated sibling
   (11,101,361 B vs the untrimmed candidate's 11,524,886 B) — but
   the ENT1 stage gives it back, and the composition's density
   (1.6589) lands *below* the untrimmed g16f16 candidate (1.7087).
3. **Output agreement collapses faster than NLL suggests.**
   OA-exact 0.180 vs the untrimmed candidate's 0.500, at a similar
   NLL class (+0.064 vs +0.050). Agreement is the more sensitive
   instrument here, and it says the composition drifts from FP32's
   behaviour far more than either stage alone did.
4. **The untested composition is the one with the outlier channel.**
   Outlier-split remains designed-and-costed only. Nothing in this
   run changes its status; a trim -> quantise -> outlier-split ->
   entropy composition cannot be claimed or refuted until the stage
   exists.

## 6. Owed item closed (ledger completeness)

ENT1 applied to the scale programme's int4clip-g128 payload
(artefacts in the entropy run dir, `pkq-int4clip-g128/`): payload
9,846,040 B -> ENT1 nibble 8,316,309 B (byte mode 8,322,105 B);
round-trip sha256 verified. Full ENT1 form (pkq prefix 615,444 B +
coded payload) = 8,931,753 B = **2.2047 params/byte**, vs the
deflated form's 9,039,564 B = 2.1784. The candidate remains
**REJECTED** (Guardian, 2026-12-31T02:24:58Z: battery 0/50, NLL
delta +3.12); this figure exists for ledger completeness and must
never be quoted without the rejection beside it.
