# STaR + AKI round tooling (branch mission/star-round)

Additions on top of main 89bb165:

- tools/ace/ace_model.cor — new subcommand:
    samplea2a MODEL.cinf ITEMS.tsv OUT.tsv K TEMP_MILLI SEED
  Temperature + nucleus (top-p 0.95) sampler for A2a checkpoints.
  K independent samples per item; per-(item,sample) InfRng seed
  (SEED + idx*100003 + j*7919); max_new=64; same stop rules as
  one_greedy_gen; output flushed every 50 items.
  Rows: idx, sample_j, structure, raw(escaped).

- tools/controller/controller.cor — new subcommand:
    star ITEMS.tsv OUT.tsv
  Executor-generated gold (rationalised) traces: derives each item
  label mechanically (ctrl_derive_label), executes it (ctrl_exec,
  the AKI role), and emits a trace in the model trace format
  <|think|><deterministic rationale><|answer|><exec text> ONLY when
  the executed text reproduces the item expected answer. Any
  mismatch/OOV fails the run. The labels subcommand output is the
  step-0 verification record (1044/1044 verified on S3-BURST).

Pipeline driver + corpus assembly (throwaway Python, labelled):
  /root/cordon-diagnosis/runs/mission-d1/star/ (README.md there).
