# Planner fixtures (Engine 2 — evaluation inputs)

All evaluation inputs are snapshotted under
/root/cordon-diagnosis/runs/engines/planner/inputs/ on the VPS.
Nothing here is training material; every file is evaluation-only.

## Model and selector heads

- Model: the frozen A2a architecture-phase checkpoint,
  /root/cordon-diagnosis/runs/archphase/ckpt/a2a/model.cinf
  (read-only; the Planner trains nothing).
- Selector heads: Stage 1's a2a-heads.txt snapshot,
  sha256 d66a495cfb0ed89df040ff57001e78001c73d205a9be34274d7eab3130b2ddba
  (source: /root/cordon-diagnosis/runs/ctrl/heads/a2a-heads.txt,
  trained by Stage 1 on the frozen pv pool only; tau 0.7 as
  recorded in the file).

## Sets

- Two-step sealed composition set (Stage 1's comp.tsv, 60 items,
  families G1-G10): sha256
  c9bc30a3cddaf34b6adc485ad489575c86f546ee671be9dd09c2572e5c307f57
  — matches the seal recorded in Stage 1's recovery record.
- Three-step composition set (this engine's gencomp3, 60 items,
  templates T1-T10, LCG seed 501002): sha256
  7c0fa855707acd8252fba6c628db5db0df59654b835badbd5a0f011d9eebb2ba
  — sealed 2026-12-30T23:19:45Z, recorded in RECOVERY-PLANNER.md
  BEFORE any evaluation used it. Evaluation-only forever; built
  only from frozen-pool structures per PLANNER.md section 5.
- Stage 1's own baseline artefact (their evalcomp output on the
  two-step set): inputs/a2a-comp-baseline.tsv, sha256
  f8e8afe5c17042835f2a4fa52ea910c1a7f104286bf1f5fc6591a180b8dd5399.

## Run artefacts

- Trace TSVs: runs/engines/planner/results/{comp,comp3}-{mode}.tsv
  for mode in oracle, router, fixed, greedy, planner; neural-only
  probe outputs results/{comp,comp3}-neural.tsv.
- Logs: runs/engines/planner/logs/ (planrun-comp.log,
  planrun-comp3.log contain the fixed/greedy/oracle/router runs;
  the final planner-mode runs were executed after the plan_solve
  completion fix and their summaries are transcribed verbatim in
  PLANNER-RESULTS.md; their trace TSVs are the results/ files
  above).
- Binary: runs/engines/planner/build/planner, built from this
  branch's tip.
