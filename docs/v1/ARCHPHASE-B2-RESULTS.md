# Model Architecture Phase — Arm B2 results: column register

Status: EXPERIMENTAL arm result. The checkpoint is EXPERIMENTAL; the
lineage does not move; nothing here is a serving candidate.

Protocol: docs/v1/MODEL-ARCHITECTURE-PHASE.md section 6 (arm B2),
adopted 2026-12-30 (arm order C1, B1, B2, A2a), launched by Andrei
2026-12-30 18:34 GMT with the sharpened bars recorded below, after
B1 reported. As in B1: (1) C1's auxiliary tens/ones heads stay active
during the burst at lambda = 0.1, as a representation guard — B2 is
measured against a factorised representation; (2) the headline is the
full sealed behavioural matrix plus the WS1 probe at BOTH numlast
and promptlast. Burst discipline identical to C1 and B1: from s2400,
the frozen 180-row place-value pool (train-r0.tsv), 800 steps,
LR 1.5e-4, grad-accum 16, seed 501001, base step 2400. No new items,
no dataset changes; the stop rule stands.

## The arm

Each delta-rule layer (l = 0, 2, 4) gains a low-rank register vector
r (D-wide), updated only at digit tokens and added to the residual
stream at every position:

- r is written through a two-factor bottleneck: u = xn1 @ A
  (A: D -> 64, stored input-major), w = u @ B (B: 64 -> D), where xn1
  is the layer's normed input — the same source the layer's q/k/v and
  decay read.
- At a digit token, r := g (.) r + (1 - g) (.) w, where the gate
  g_t[d] is the layer's own per-head decay at the same token,
  broadcast over head slices (design decision: no new gate
  parameters; the decay machinery is the layer's existing learned
  per-position retention signal).
- r joins the residual stream at the x_mid formation
  (x_mid = x_in + wo . mix_out + r_t), delta layers only — the same
  join point as the mixer's own output (design decision: the
  register is a second state readout beside the delta rule's S
  readout, not an input feature; that is what makes the arm
  state-side where B1 was input-side).
- Parameters: 65,536 per delta layer, 196,608 total (+0.998% of
  19,692,080). The factors live outside InfModel in a checksummed
  sidecar (reg.bin: "RGB2" header, weights + Adam moments, FNV-1a),
  covered by a five-file freeze manifest — the CINF format and every
  stock reader stay untouched, the B1 sidecar pattern. The factors
  carry their own AdamW (the C1 heads' schedule, no weight decay),
  stepped once per optimiser step from per-lane gradients.
- Pool scan: the frozen pool exercises 1,117 register writes over
  682 digit runs.

## Amendment A — reset semantics (deviation from section 6, argued)

Section 6 says the register resets "at digit-run boundaries"; its
parenthetical implementation sketch (reset at the first non-digit
after a run) would make r identically zero at promptlast in every
probe format — and promptlast is this arm's registered judgement
surface (bar (ii) below, inherited from B1's lesson that the decision
position is where transfer must show). The implementation therefore
resets r at the FIRST DIGIT of a new run, before that digit's write,
and lets r persist across non-digit gaps holding the most recent
number. "Cleared between numbers" is preserved in the only form
compatible with the arm's purpose: the register always holds exactly
one number — the current or most recent one — and a new number's
first digit clears the old one before overwriting it.

## Amendment B — initialisation (deviation from section 3, argued)

Section 3's blanket rule (new branch zero-initialised) cannot apply
literally to a two-factor product: each factor's gradient is
proportional to the other factor, so A = B = 0 gives identically
zero gradients — a dead arm by construction, not a measurement. The
implementation sets B = 0 exactly and A ~ N(0, 1/D) (inf_rng seed
777001). B = 0 preserves the property section 3 actually requires —
the step-0 function is identical to s2400, proven by the 1-step
transplant below. Nova v1 used the same resolution (B exact zeros).

## Implementation findings (caught by the pre-burst evidence)

1. **Swapped GEMM widths.** Both inf_mm_nt_add calls in the register
   backward were first written with the contraction and output
   widths swapped (the contract is dX[M, K] += dY[M, N] @ W[K, N]^T:
   K is dX's width, N the contraction width). The first burstb2 run
   stopped on an invalid gradient norm — the mis-shaped call wrote
   out of bounds. The finite-difference check localised it: dA was
   identically zero while dB was already correct. Fixed before the
   burst; the FD check then passed in full (below).
2. **Copy-on-assignment.** Nested-array assignment in this runtime
   copies values: an alias test (mutate the source after assignment,
   read through the buf) shows the buf does not see the mutation.
   The trainer therefore re-installs the stepped factors into every
   lane buf after each optimiser step (copy-in). Without it the bufs
   would train against the initial factors forever while the sidecar
   advanced on their gradients.
3. **Side finding — B1's table was invisible during its own burst.**
   Re-running burstb1 and burstc1 for 50 steps on this build gives
   bit-identical trajectories at every printed step (step 25 loss
   1.8229671617792313, step 50 loss 0.18564418272098923, aux figures
   identical), while B1's table demonstrably trained (frozen row
   norms 0.0248 / 0.0203) and its cold check, which installs the
   table, differs from C1's (0.17652 vs 0.17084). The same
   copy-on-assignment semantics explains it: B1's table, installed
   once before the burst, never entered the training forward; the
   model weights trained exactly as C1's did, and the table trained
   blind on gradients computed at table = 0. B1's reported
   end-state — frozen model plus trained table, probed with the
   table installed — stands as measured. What does not stand
   unqualified is the mechanism reading "input-side place
   availability is ruled out": the model never had the table present
   while learning. B2's headline comparison against B1's matrix
   numbers is unaffected (they are the artefact's measured
   behaviour); the phase's interpretation of B1 should carry this
   caveat.

## Transplant evidence (all pass, on the burst build)

- Stock 25-step burst bit-for-bit: window loss 1.8229961573286042,
  manifest c71ed96fd846b9e40af924a6ee78d8f250b90d098fb73b64bbbe496814b7d813,
  cold_loss 0.36571483851665526 — identical to the C1/B1 records.
- 1-step burstb2 vs 1-step stock: model.cinf / m.cinf / v.cinf
  SHA-256 identical (8ff9a12b..., 36004c04..., 2ba36f6a...); step-1
  main loss 3.77145324246015 in both. burstb2's cold_loss
  (4.400716804101834) differs from stock's (4.401371980183466) by
  design: it is evaluated with the stepped register installed, and
  equality is a step-0 property, exactly as B1 recorded for its
  table.
- Zero sidecar: probeb2 with an all-zero reg.bin on s2400 reproduces
  the stock probe on the fit set byte-for-byte; actdumpb2 with the
  zero sidecar reproduces the verified s2400 WS1 dump byte-for-byte
  on all 7,290 standard rows (the reg rows are additional).
- Finite-difference gradient check (pool item 0, B installed
  nonzero so both factor paths are live; analytic gradients are
  0.0625 x the FD of the returned mean loss, the masked backward's
  batch_scale convention): 24 sampled register-factor entries
  across L0/L2/L4 match FD with relative error <= 0.05 on every
  entry of material magnitude (larger only at the ~1e-6 FD noise
  floor); the shared paths the register touches match too —
  w_decay L0 (the gate path through da_logit) <= 0.0031, wq L0
  (the dxn path) <= 0.029.

## Pre-registered judgement (Andrei's sharpened bars, committed pre-burst)

(i) **Guard.** numlast tens >= 0.60 at at least one of L1–L3 with
value >= 0.85 in the SAME window. A factorisation that survives
only by shifting deeper is a guard failure — B1's failure mode,
named in advance.
(ii) **Judgement surface.** The arm is judged at promptlast (the
decision position) AND on the full sealed behavioural matrix —
never on probe geometry alone.
(iii) **Canary.** fit >= 58 and gen >= 55 (the registered floors)
must hold. parts_missing is the canary family: winning phrasing by
losing parts_missing repeats B1's trade and is a FAIL regardless of
phrasing gains.

Headline comparison: phr1/phr2 against C1 (7/3) and B1 (10/8). A B2
win = phrasing at or beyond B1's level WITHOUT B1's fit/gen cost,
guard intact in-window. Carry and code stay in the matrix (expected
0; any movement is signal).

From the phase doc, also registered: tens decodable from r itself
at >= 0.90 after the tens token, with the residual-stream tens
marginal following r's; the asked/unasked asymmetry shrinking. Kill
criterion: tens not decodable from r (< 0.35) at either readout
position after the burst — the model does not use a dedicated
channel even when given one, the binding constraint is the
objective's indifference (Family C), and no further state machinery
is designed until C has reported.

## Results

TO BE COMPLETED AFTER THE BURST: freeze record and register norms;
the full matrix beside C1 and B1; the WS1 probe at numlast and
promptlast plus the reg readout (tenspos / numlast / promptlast);
unedited samples; the verdict in the pre-registered language; what
the result rules in and out for A2a and for the phase's substrate
question.
