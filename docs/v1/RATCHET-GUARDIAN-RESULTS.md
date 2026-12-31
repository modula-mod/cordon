# Ratchet Guardian — results (Density Engines Programme, Engine 1)

Gate G-D0: **PASS.** The Guardian tells the known-good from the
known-bad on its own runs, the ratchet advanced only on
capability-preserving evidence, and rollback is demonstrated.
Branch `density/guardian`; design + registered tolerances in
`docs/v1/RATCHET-GUARDIAN.md` (tolerances committed before the first
run, `f438e5e`; broadened evidence bar registered as Rev.2, `80e38bd`,
before the first run it affected). Tool: `tools/guardian/guardian.cor`.
State + full records: `/root/cordon-diagnosis/runs/density-guardian/`
(`record-<id>.txt` per submission, `accepted.txt`, `ledger.md`).
Public ledger: `docs/v1/DENSITY-LEDGER.md`.

## The ledger so far (verbatim lines)

```
2026-12-31T01:40:16Z | s90163-fp32-genesis | guardian-selftest | b | 78772468 | 0.2499868355019675 | 1 | 3.3222787414670156 | - | GENESIS-ACCEPTED | -
2026-12-31T01:42:58Z | s90163-int8-bcq | quantisation-curve | b | 20616001 | 0.9551842765238515 | 1 | 3.3219109375989224 | -0.0003678038680932083 | ACCEPTED | s90163-fp32-genesis
2026-12-31T01:45:58Z | s90163-int8g512 | quantisation-curve | b | 18293655 | 1.0764431711432187 | 2 | 3.323224462799961 | 0.0013135252010387788 | ACCEPTED | s90163-int8-bcq
2026-12-31T02:04:42Z | s90163-int2maxabs-bad | guardian-selftest | b | 2793533 | 7.049166771969402 | 0 | 128.89391766884026 | 125.5706932060403 | REJECTED | s90163-int8g512
2026-12-31T02:24:28Z | s90163-int4clip-g64 | quantisation-curve | b | 9919882 | 1.9851123229086798 | 0 | 6.442954102817581 | 3.11972964001762 | REJECTED | s90163-int8g512
2026-12-31T02:24:58Z | s90163-int4clip-g32 | quantisation-curve | b | 11441007 | 1.7212 | 0 | 6.460371304642403 | 3.137146841842442 | REJECTED | s90163-int8g512
2026-12-31T02:24:58Z | s90163-int4clip-g128 | quantisation-curve | b | 9039564 | 2.1784 | 0 | 6.4450355878693575 | 3.1218111250693965 | REJECTED | s90163-int8g512
```

## G-D0 evidence

**Genesis (baseline reproduction).** FP32 s90163 measured directly on
the pinned harness: battery neural **1/50**, held-out NLL
**3.3222787414670156** — the estate's recorded baselines, reproduced
exactly. Registered as accepted artefact #0.

**Known-good ACCEPTED.** The served INT8 bcq artefact (20,616,001 B,
0.9552 params/byte): battery **1/50** (non-inferior), NLL
**3.3219109375989224**, delta **−0.0004** vs FP32. Verbatim Guardian
output: `VERDICT: ACCEPTED — s90163-int8-bcq is now the accepted artefact`.

**Frontier advanced.** int8g512 (the quantisation programme's pipeline
form: header + f32 scales + DEFLATE codes, 18,293,655 B, **1.0764
params/byte**): battery **2/50**, NLL 3.323224462799961, delta +0.0013
vs the bcq line. ACCEPTED; it is the current accepted artefact. Both
INT8 lines stand as the accepted frontier, exactly as the quantisation
programme measured them (its figures and the Guardian's agree digit
for digit).

**Known-bad REJECTED.** The December recipe reproduced on the real
checkpoint (per-tensor maxabs INT2, `docs/PANDORA-SCALE.md`; 2,793,533 B,
7.0492 params/byte, weight RMSE 1.45476): battery **0/50**, held-out
NLL **128.89391766884026** — delta **+125.57** against a tolerance of
+0.05. Verbatim: `VERDICT: REJECTED — s90163-int2maxabs-bad (accepted
artefact unchanged: s90163-int8g512)`, with both failure reasons printed
(battery and loss).

**Rollback demonstrated.** `accepted.txt` sha256 before the bad
submission: `84eba1bc0aa4cdd4d5bd4914d0f3ad9c970bc5029ddb14413f87eb005cf46946`;
after the rejection: identical. Candidates never overwrite; the pointer
moves only on acceptance. The same held after the int4clip rejection.

## First real judgement: int4clip REJECTED at every group size

Acting on the quantisation programme's verdict (2026-12-31 01:25,
paired evidence on the same pinned harness), and confirming g64 on a
full Guardian run:

- g32 (1.7212 p/B): battery 0/50, NLL 6.460371304642403 (Δ +3.138 vs FP32)
- g64 (1.9851 p/B DEFLATE; 2.0020 p/B in the programme's ENT1 entropy
  form — same candidate, entered in the ledger only as rejected):
  battery 0/50, NLL 6.442954102817581 (Δ +3.120 vs FP32; the Guardian's
  own run reproduced this NLL exactly)
- g128 (2.1784 p/B): battery 0/50, NLL 6.4450355878693575 (Δ +3.123 vs FP32)

Mechanism, programme-measured: the p99.9 clip (threshold 0.2062)
shears this checkpoint's heavy-tailed outliers (weights reach ≈4.48;
max error 4.278 on the top 0.1%). Generation collapses to a single
repeated token — the Guardian's own g64 record samples open with a
prompt answered by an unbroken run of `8`s. The failure is the clip
rule on this checkpoint, not the 4-bit width: a diagnostic variant
(int4maxabs-g64, per-group maxabs, NO clip) is queued in the
quantisation driver to separate width from clip rule, and will arrive
as the next candidate.

## Broadened bar (Rev.2) — status

Every Guardian record from the genesis run onward carries sampler
latency and peak RSS (measured via `/usr/bin/time -v`) beside bytes,
density, loss, battery and the verbatim samples. Output agreement with
FP32 and unfamiliar-question correctness are recorded as
`PENDING-ADAPTIVE-INSTRUMENT` until the Adaptive programme
(`density/adaptive`, the first feeder under the broadened bar) pins
their definitions; the genesis record carries the FP32 reference
values (agreement 1.0 by definition). No acceptance rests on a pending
field. Tolerances and ratchet mechanics are unchanged.

## How the other six engines submit

A directory containing `candidate.txt` (format in
`docs/v1/RATCHET-GUARDIAN.md` §Submission interface), then:

```
./build/guardian submit --state /root/cordon-diagnosis/runs/density-guardian \
  --ledger docs/v1/DENSITY-LEDGER.md --manifest <candidate_dir>/candidate.txt
```

(run under `modula-agent-run`). Exit 0 = accepted, 3 = rejected,
1 = error. The verdict, full numbers and unedited samples land in
`record-<id>.txt` in the state dir and as one line in the ledger.
Judgement is always against the last ACCEPTED artefact — currently
**s90163-int8g512 at 1.0764 params/byte** — never against FP32.

## Standing state and what's next

- Accepted frontier: INT8 — bcq 0.9552 p/B as served; int8g512 1.0764 p/B.
- Programme target (registered in the ledger): the first
  capability-preserving accepted artefact at **20–50 params/byte**.
  Nothing is close yet; the ledger now shows the curve honestly —
  density bought by the clip rule or the maxabs rule is recorded as
  loss, not progress.
- Expected next candidates: int4maxabs-g64 (diagnostic, quantisation
  driver), then the Adaptive programme's first feeder submissions.
- The Guardian's claim-(a) lossless path is implemented (decoded-hash
  equality) but not yet exercised by a real (a) candidate; Entropy and
  Dictionary (exact mode) will be its first users.
