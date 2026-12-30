# Representation Experiments — design (Cordon Mind track, Workstream 2)

Status: DESIGNED 2026-12-30. SUPERSEDED as the running protocol by docs/v1/REPRESENTATION-INVESTIGATION.md (2026-12-30), which merges this design with ATOMIC-COMPETENCE.md S5; results are recorded there.
Governing rule (Andrei, 2026-12-29): if the atomic curriculum fails again
under a reasonable budget, datasets stop changing and number
representation / architecture is investigated. These experiments are that
investigation, prepared in parallel and run at calibration scale.

## Measured starting facts (tools/mind/mind_probe.cor `toknum`, 2026-12-30)

- BPE-768 = 256 byte tokens + 512 merges. The ONLY all-digit tokens are
  the ten single bytes '0'..'9' (ids 48..57). **There are no multi-digit
  tokens.** Every number is already tokenised digit-by-digit:
  '95' -> ['9','5'], '328' -> ['3','2','8'], '123456' -> 6 tokens.
- The 512 merges are dominated by English fragments ('er', ' the ',
  'mb', ': ', 'what ') — the merge table was learned from the general
  corpus, not from arithmetic text.
- Consequence: the naive experiment "BPE vs digit-per-token" is MOOT —
  digit-per-token is already the serving representation. The burden of
  place value falls entirely on position + the recurrent/attention state:
  the model sees '9' then '5' and must itself maintain which is tens.
- Workstream 1 adds the internal evidence: the learned solution is a
  distributed, format-bound (tens, ones) PAIR code — the pair jointly
  decodable at 0.89-0.98, the tens as an independent variable at
  0.20-0.28 (chance 0.111), no place-selective units. See
  NEURON-PROBES.md.

## The live variables

All arms transform ONE underlying item pool (same numbers, templates,
counts, traces) at text level; the only variable is how numbers render.

- **R0 — control.** Current format: plain digits, most-significant
  first, variable length, no markers.
- **R1 — explicit place markers.** Each digit carries its place:
  95 -> '9t5o', 328 -> '3h2t8o' (h/t/o = hundreds/tens/ones), applied to
  operands in prompts and to numbers inside think-traces and answers.
  Hypothesis: making place an input feature instead of an inference
  removes the exact burden WS1 probes — and should show up internally
  as a factorised tens readout.
- **R2 — least-significant-first in traces.** Prompts stay natural;
  numbers inside think-traces render ones-first (computation order).
  Hypothesis: carry/borrow propagation aligns with generation order.
- **R3 — fixed-width zero-padding.** Operands padded to width 3
  (95 -> '095'): places align by absolute string position.
- **R4 — retrained number-aware BPE** (design only at this scale):
  merges that include digit pairs/triples. NOT burst-testable — the
  vocabulary is pinned by checkpoint lineage; changing it is an
  architecture decision for the next from-scratch config, informed by
  R0–R3, not a burst arm.

## Protocol (identical across arms)

- Families: pv L1 (place value) + carry L1 (place value in use).
- Base: the same verified checkpoint (s2400) for every arm.
- Burst: 800 steps, LR 1.5e-4, grad-accum 16, same seed — the a1
  configuration, but pure single-purpose mixes (no code replay) so the
  representation is the only difference.
- Measure: per-arm generalisation sets (unseen operands; the SAME
  underlying numbers in every arm), fit and gen accuracy, scored by the
  standard ACE probe. Report per-structure, not just totals.
- Decision rule, stated in advance: an arm is a representation lever
  only if it beats R0's gen accuracy by >= 15 points on pv AND does not
  lose on carry at equal budget. Anything smaller is noise at this scale
  and the conclusion is that representation (at text level) is not the
  binding constraint — the investigation then moves to state capacity
  and architecture (WS1 evidence + CORDON-MIND.md).

## First run

R0 vs R1 on pv L1 (the marker arm is the most informative single
comparison). Train pool: the 180 pv items of the a1 mix, untransformed
(R0) and place-marked (R1); gen: the atomic programme's gen-pv-l1 set
(60 unseen-operand items) in each arm's rendering. Runs only in box
gaps, under modula-agent-run, never as the heaviest job on the box.

## Results

[TO BE FILLED WHEN THE ARMS LAND]
