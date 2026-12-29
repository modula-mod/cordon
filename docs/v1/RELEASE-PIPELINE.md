# Cordon One — Release Pipeline

Built 2026-12-29 (branch `cordon-one/first-useful`) so that publishing a
model is a prepared act: everything below runs end-to-end today; the
only steps left for a real release are the candidate verdict and
Andrei's tap. Nothing in this pipeline publishes, deploys, or touches
the live preview.

## Components

| Piece | Path | What it does |
|---|---|---|
| Serving-artefact tool | `one/release/serve_tool.cor` (binary `build/serve-tool`) | FP32 checkpoint -> int8 `weights.bcq`; dequantise round-trip; artefact-native verbatim sampler |
| Measurement pack | `tools/release/measure_pack.py` | One scripted run -> the release's numbers + a filled scoreboard row |
| Certification diff | `tools/release/cert_diff.py` | The mandatory pre-certification structure/shape diff, certification-side |
| Release notes | `docs/v1/RELEASE-NOTES-DRAFT.md` | Draft with PENDING cells the pack fills |

## 1. Serving artefact (FP32 -> int8)

Andrei's V2 decision (2026-12-29 21:05): train FP32, quantise the
*serving* artefact separately, and prove no capability regression with a
paired check before promotion. The quantiser is the born-compressed
calibration's own machinery (`one/bc/bc_quant.cor`, unchanged): int8
codes, one f32 scale per 512-element block (max-abs/127), CDS Huffman
payload, `BCQW` magic. `serve-tool quantise` cold-reloads the written
file and requires tensor equality before it reports success — a corrupt
artefact cannot slip through silently.

`serve-tool dequantise` writes the FP32 round-trip: exactly the weights
the artefact represents at inference (serving dequantises into FP32
scratch). All paired probes run on that file with the standard runners,
so FP32 and int8 arms are measured like with like.

## 2. Measurement pack

`measure_pack.py --ckpt DIR --name NAME --step N --out DIR
[--probe-sets a.txt,b.txt] [--atomic-results DIR] [--eval-ws DIR]`

In order: identity (manifest + model sha256, cursor step/tokens) ->
quantise -> paired strict battery (v1-eval, 4 modes x 50, both arms)
-> paired ACE probes on the given sets -> serving RAM (peak RSS of the
servegen load path, bcq vs f32, `/usr/bin/time -v`) -> atomic
micro-gate summary (when the candidate is an atomic checkpoint) ->
verbatim samples from both arms. Outputs: `measurements.json`,
`report.md`, `scoreboard-row.md`.

Known boundary, stated honestly: the strict-battery arm loads through
the V1 verified-checkpoint format. ACE burst checkpoints (the atomic
candidates) are frozen in the burst format, so until the battery
harness accepts burst freezes, atomic candidates are measured by the
ACE probes + micro-gate summary arms of the pack, which are
format-native to them. The s90163 rehearsal below exercises the battery
arm; the pv-l1-a1 probe arms were exercised by the atomic track itself.

## 3. Certification readiness

`cert_diff.py` is the certification-side implementation of
CERTIFICATION.md's mandatory pre-run gate: the candidate's full
training material is diffed against the sealed forms' structure tags
and abstracted question shapes (the ace_diff signature machinery,
imported unchanged). Collision -> exit 1 and the affected form is
invalidated for replacement + re-seal; clean -> certification is a run,
not a project.

Evidence (2026-12-29):
- Real run, atomic programme mixes (1,762 items) vs sealed forms
  (1,200 items, 252 distinct shapes): **CLEAN, exit 0**.
- Planted-collision self-test (a form-A question with changed numbers,
  plus its structure tag): **both collisions caught, exit 1**.

## 4. Rehearsal on s90163 (the fallback candidate)

Full pack run against the served V1 checkpoint s90163 (QA copy at
`/root/qa-eval-s90163`, read-only; the live preview was not touched).
Run outputs: `/root/release-runs/rehearsal-s90163-v2/` on the VPS;
report copied to `docs/v1/evidence/release-rehearsal-s90163.md`.

| Measure | FP32 | int8 artefact | Delta |
|---|---|---|---|
| Serving weights | 78,772,468 B | **20,616,001 B** (0.2617×) | 3.82× smaller |
| Strict battery neural | 1/50 | 1/50 | **0** |
| Strict battery neural-think | 1/50 | 1/50 | **0** |
| Strict battery model01-assisted | 9/50 | 9/50 | **0** |
| Strict battery tool-assisted (workspace) | 18/50 | 18/50 | **0** |
| ACE probe gen-pv-l1 | 0/60 | 1/60 | +1 (floor noise) |
| ACE probe code-var | 0/16 | 0/16 | 0 |
| ACE probe phrasing-pv-l1 | 1/60 | 1/60 | 0 |
| Serving RSS (servegen) | 317,144 KB | 179,360 KB (~175 MiB) | −43% |

Notes, honestly: the battery FP32 arm reproduces the independent QA
run's scores exactly (1/1/9/18), validating the pack's battery path.
The probe sets are atomic-programme sets; s90163 (V1) sits at floor on
them, as expected — the paired deltas, not the levels, are the
rehearsal's object, and they show no compression regression. Serving
RSS of ~175 MiB is the servegen load path (dequantise-to-scratch plus
generation scratch) and is **above** the V2 contract's <150 MiB target;
it is reported as measured, not adjusted.

Rehearsal scoreboard row:

| Cordon One V1 s90163 (rehearsal) (step 90163) | neural 1/50 - think 1/50 - tool-assisted 18/50 | 19692080 | 19604602 | artefact 20616001 B int8, serving RSS 175.2 MiB | measured by release pack 2026-12-29 23:33 GMT; manifest 802001d1d64c |

## Release sequence (when a candidate is chosen)

1. Candidate verdict recorded (lineage rule: demonstrated improvement
   + approval; experimental checkpoints are not candidates).
2. `cert_diff.py` over the candidate's complete training material.
3. `measure_pack.py` on the frozen candidate -> scoreboard row.
4. Release notes filled from the pack; failures stated, not buried.
5. Andrei's tap. Only then: artefact + notes + row published together.
