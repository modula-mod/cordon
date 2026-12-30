# Model Architecture Phase — Cordon One

**Status: DESIGN ONLY — written 2026-12-30, before the representation
investigation's verdict lands, so the phase can start the day the
verdict does. No training has been run under this document, no code
has been changed, and nothing here is a result.** Commissioned by
Andrei's direction of 2026-12-30 10:13 ("work more on the model
itself"), as the designed successor to REPRESENTATION-INVESTIGATION.md
§8's sketch, which this document supersedes as the phase's protocol.

**Entry condition.** This phase is entered on the representation
investigation's decision rule (REPRESENTATION-INVESTIGATION.md §6):
the best notation arm gains **< 15 points** on every axis against R0 —
notation ruled out as the binding constraint. §8 also sequences the
case where a notation arm *is* a lever; the phase is smaller there,
but not empty. Either way, the arms below are the menu, the protocol
is fixed in advance, and the verdict that opens the phase is recorded
in REPRESENTATION-INVESTIGATION.md §9 before any arm here runs.

**The stop rule still governs.** Dataset changes remain STOPPED
(ATOMIC-COMPETENCE.md §3.1). Every arm in this phase changes the
*model* — its state, its structure, or what its loss pays for — on
the **identical item pool** the investigation used. The one arm that
touches the boundary (C3) is flagged for Andrei's ruling before it
may run (§6.3).

---

## 1. The evidence this design stands on

1. **The pair code (NEURON-PROBES.md §3–§4).** After a burst that
   took place value to 54–58/60 on unseen operands, the 90-way VALUE
   of a two-digit number is decodable at its last digit position at
   0.89–0.98 — but the **tens marginal is unmoved (0.20–0.28, chance
   0.111)** and ones is 1.000 only because it is the current token.
   The learned code is an entangled (tens, ones) pair code: there is
   **no reusable tens variable in the residual stream** for a new
   context to read. Single-unit tens selectivity *fell* during the
   burst (max F 53 → 25). The readout at the answer position is
   format-conditioned (per-format 0.97–1.00, pooled ~0.50).
2. **The behavioural mirror (ATOMIC-COMPETENCE.md §3.1).** Transfer
   follows procedural similarity to a trained family, not the
   abstract operation: trade-for-tens 10/10, ten-more 0/10. A model
   with no tens variable cannot build new procedures on one.
3. **Weight-delta geography (NEURON-PROBES.md §2).** The burst's
   change was distributed across the whole stack (output projections
   moving 3–4× the input projections; tied `wte` most of all, rel
   delta 0.468). No localised circuit was carved — the objective
   found the shallow solution everywhere at once.
4. **The architecture the state lives in (`inf/inf_core.cor`).**
   Cordon-Inf is a hybrid: even layers are **gated delta-rule
   recurrent layers** whose per-head state is an HD×HD matrix
   (H=8, HD=64 → 32,768 floats of state per layer); odd layers are
   sliding-window attention (W=128) with analytical RoPE and **no
   positional embedding table**. Digit state must be carried by
   (a) the delta-rule matrices, (b) the 128-token window, or
   (c) the residual stream. There is nowhere else for "tens" to live.
5. **The diagnosis, updated (NEURAL-DIAGNOSIS.md).** H6 (data) was
   PRIMARY and H5 (capacity/optimisation) CONTRIBUTING — the verdict
   that froze the V2 config (V2-BEST-MODEL-BUILD.md §1). The atomic
   programme has since done the data work properly and hit the
   representation wall; the config freeze's own condition for
   amendment — "gate evidence that names capacity as the binding
   constraint" — is what the probes now supply. §9 answers the shape
   question on that basis.
6. **The envelope (BORN-COMPRESSED-CALIBRATION.md; release
   rehearsal).** Serving int8 artefact for the frozen config
   measured **20,616,001 B** (≈1.047 B/param); born-compressed
   serving weights 21,175,145 B; serving RSS measured **175.2 MiB**
   — already *over* the <150 MB target before any arm adds a byte.
   Every arm below is costed against this envelope, and arms that
   break it are marked as requiring evidence, per Andrei's smallness
   amendment: smallness is a constraint to innovate within, not a
   refusal of scale when evidence calls for it — but every parameter
   is earned by a named gate, in advance.

## 2. Protocol invariants (identical for every arm)

- **Item pool and probe sets:** exactly the investigation's — the
  180 pv rows of `mix-pv-l1-a1.tsv`, the same sealed sets (fit /
  gen / phrasing 1 / phrasing 2, n=60 each), the same code
  spot-check (15/16) and carry spot-probe (60). An arm completes
  the matrix only at the atomic bars (fit ≥95%, gen ≥95%, phrasing
  ≥90% both probes); the phase's comparative verdict uses the
  investigation's lever bar (below).
- **Burst discipline:** 800 steps, LR 1.5e-4, grad-accum 16, seed
  501001, from the s2400 base — the a1/investigation configuration —
  wherever the arm is shape-compatible with s2400 (§3). One burst
  at a time, clean box windows, `modula-agent-run`, durable
  hash-verified checkpoints. Every checkpoint EXPERIMENTAL; the
  canonical lineage does not move.
- **One variable per arm.** An arm changes exactly one thing from
  the matched control. A combination is a new arm, admissible only
  after both parents have been measured singly (§8).
- **The matched control** for every arm is the investigation's R0
  result (same pool, same protocol, frozen config, plain digits).
  Arms that change the serving notation (none in families A–C do —
  they are all notation-neutral, R0 rendering) are out of scope by
  construction: this phase varies the model, not the text.
- **Lever bar (behavioural):** an arm is a lever iff it beats R0 by
  **≥15 points** on unseen operands OR either phrasing axis,
  without collapsing elsewhere (fit within 5 points of R0; carry
  spot-probe not below R0's) — the investigation's rule, unchanged.
- **Probe gate (internal):** behaviour alone does not promote an
  arm. Every arm's checkpoint is re-probed with the WS1 method
  (`tools/mind/mind_probe.cor`, same controlled grid: 90 two-digit
  numbers × 3 trained formats) and judged on the factorisation
  metric of §4 *as well as* the matrix. An arm that moves behaviour
  while the tens marginal stays in the pair-code band is recorded
  as another shallow solution, not as the fix.
- **Kill rule (all arms):** an arm is killed — recorded, checkpoint
  kept as evidence, never re-run with tweaked knobs under the same
  name — if it fails the lever bar AND fails the probe gate, or if
  fit collapses >5 points below R0, or the code spot-check falls
  below the atomic preservation floor (fit <13/15 or var <6/16).

## 3. Shape compatibility — how an architecture arm bursts from s2400

Config-changing arms cannot naively continue from s2400; pretending
otherwise would void the comparison. Three cases, each specified:

- **Shape-preserving arms** (A3 window, C1–C3 objectives, B1/B3
  additive tables): all existing tensors keep their shapes. New
  parameters are **zero-initialised**, so the arm's step-0 function
  is *identical* to s2400's — the burst measures what the new
  machinery learns, not a transplant shock. Burst protocol
  unchanged.
- **Transplant arms** (A1 depth, A4 MLP width): new capacity is
  added in a function-preserving way. A1 **appends** two layers at
  the end (indices 6, 7 — appending, not inserting, because layer
  kind is index parity in `inf_layer_kind`, and appending preserves
  every existing layer's kind) with their output projections
  (`wo`, `w2`) zero-initialised, making each new block ≈ identity
  through its residual at init. A4 **zero-pads** the MLP: new hidden
  units get zero `w1`/`w3` rows and zero `w2` columns, hence are
  silent at init. Burst protocol unchanged; the transplant itself
  is verified before the burst (the transplanted checkpoint must
  reproduce s2400's probe scores exactly — a transplant that moves
  a score is a bug, not an arm).
- **Reshape arm** (A2 head geometry): H is a *view* over the D×D
  projections — `wq/wk/wv/wo` shapes are unchanged; only the
  per-head gate vectors (`w_decay`, `w_beta`, biases; 2·D·H + 2·H
  values per delta layer) are re-sized, re-initialised by
  splitting/merging the parent heads' values. This is the one
  named discontinuity in the phase; it is confined to ≤0.1% of
  parameters and is recorded in the arm's manifest.
- **Not burst arms at all:** anything that changes D (the residual
  width) breaks every tensor including the tied embeddings, and
  number-aware BPE (investigation R4) changes the vocabulary. Both
  are from-scratch decisions and appear only as inputs to §9.

## 4. The headline metric — factorisation, defined in advance

At **numlast** (the number's last digit position), residual stream
(`xin`), WS1 method, chance levels: tens 0.111, ones 0.100, value
0.011. The pair-code band is tens ∈ [0.20, 0.28] with value ≥0.89.

- **Factorised:** tens marginal **≥ 0.60** at ≥1 of L1–L3, with
  90-way value ≥ 0.85 at that layer, **and** the pooled-vs-per-format
  gap at the answer position ≤ 0.15 (the format-bound readout
  dissolving is part of the claim).
- **Partial:** tens 0.35–0.60 — the geometry is moving; the arm is
  evidence about the mechanism, not yet the fix.
- **Pair code persists:** tens < 0.35 — whatever the behaviour did,
  the internal variable this phase exists to create did not form.

Secondary probe readouts, reported for every arm: per-unit tens
selectivity (did any units specialise this time?), the
asked/unasked asymmetry at the answer position, and — for arms that
touch the delta-rule state (A2, B2) — value/tens decodability read
directly from the state matrices S, not only from the residual
stream.

## 5. Family A — state capacity

### A1 — Depth at constant parameters (more state transitions per token)

- **Change:** L6 → L8 (delta layers 3 → 4, window layers 3 → 4),
  MLP 1408 → 896 to hold size: **19,833,408 params (+0.72%)**,
  int8 ≈ 20.8 MB, stream state 1,966,112 → 2,621,480 B. Transplant
  per §3 (append, zero-init output projections).
- **Hypothesis:** digit state must survive more sequential
  transformations than 6 layers provide; a fourth delta-rule layer
  gives the tens value one more write/read cycle per token at
  essentially the frozen config's price.
- **Probe prediction:** if depth binds, tens marginal at numlast
  rises into the partial band or better at L2–L4 (the new layers'
  readouts are reported separately), and value decodability stops
  decaying after L3 (base profile: 0.978 → 0.604 by x_final).
- **Cost:** +0.72% params; throughput cost ≈ +8–12% per token at
  equal batch (two more blocks, narrower FFN); serving state
  +0.65 MB per stream — inside envelope.
- **Kill criterion:** lever bar failed AND tens < 0.35 at every
  layer → depth at constant size is not the constraint; the arm is
  not retried at L10 in this phase (that would be scale-seeking,
  not diagnosis).

### A2 — Head geometry: the delta-state dimension itself (HD)

- **Change:** H8/HD64 → **H4/HD128** (arm A2a) — the per-head
  delta-rule state matrix grows 64×64 → 128×128 (state per delta
  layer 32,768 → 65,536 floats; total stream state 2,359,328 B) at
  **19,679,768 params (−0.06%)**. The mirror arm **A2b (H16/HD32**,
  state per layer 16,384 floats, 19,716,704 params) runs only if
  A2a shows a partial signal, to establish the direction of the
  effect. Reshape per §3.
- **Hypothesis:** the tens variable must be *stored* somewhere
  between its token and its use, and the only writable store is
  the delta-rule matrix — a 64×64 associative state per head,
  shared across the whole stream's key–value traffic, is where the
  variable drowns; doubling HD gives the state room to keep a
  digit column distinct.
- **Probe prediction:** tens decodability read from the state
  matrices S themselves rises first (the store holds it), then the
  residual-stream tens marginal follows into ≥0.35; ones stays
  1.000 (it was never the problem).
- **Cost:** ≈0 params; state RAM +0.39 MB/stream (A2a); throughput
  ≈ neutral (same FLOPs in the projections; larger state updates
  in the recurrence).
- **Kill criterion:** state-readout tens stays at chance-band and
  residual tens < 0.35 → the store's size is not what loses the
  variable; suspicion moves to the objective (Family C) and the
  write/read gates, not to a bigger store.

### A3 — Window W128 → W256 (longer direct span)

- **Change:** W only. **Params identical** (there is no positional
  table to grow); stream state 1,966,112 → 3,538,976 B (window KV
  doubles). Shape-preserving; bursts from s2400 directly.
- **Hypothesis:** the diagnosis recorded training items up to 132
  tokens against a 128 window — spans that overflow the window are
  carried only by the delta layers; a 256 window lets attention
  itself hold a whole item's digits in direct view, removing one
  forced hand-off where place can be lost.
- **Probe prediction:** the *answer-position* readout improves
  (pooled accuracy rises toward the per-format figures) more than
  the numlast marginal — this arm predicts a readout-side, not
  storage-side, effect; if numlast tens moves instead, the
  prediction is wrong in an informative way and is recorded as such.
- **Cost:** 0 params; +1.57 MB state/stream; attention FLOPs on the
  window double (small share of total); serving RSS impact minor
  but measured, given RSS is already over target.
- **Kill criterion:** no axis moves ≥5 points and pooled readout
  unmoved → window span is not implicated; W stays 128.

### A4 — Wider MLP (FFN capacity), envelope-flagged

- **Change:** MLP 1408 → 1664 at L6/D512: **22,051,376 params
  (+12.0%)**, int8 ≈ 23.1 MB — **outside the ~20 MB serving class**.
  Zero-pad transplant per §3.
- **Hypothesis:** WS1 found value decodability already high in the
  FFN hidden activations at L0 (0.533 base) — the FFN is where the
  pair code is *written*; more FFN width may let it write a
  factorised code instead.
- **Probe prediction:** h_act value decodability saturates earlier
  (L0–L1) and — the discriminating claim — tens marginal in h_act
  rises above the residual-stream figure, i.e. factorisation
  appears in the FFN before the stream.
- **Cost:** +12% params and artefact; this arm may only be *run*
  as diagnosis. Promoting its shape requires the §9 earned-scale
  gate (lever + factorised probes) and Andrei's decision; a
  behavioural win without factorisation does not earn the size.
- **Kill criterion:** pair code persists in h_act (tens < 0.35) →
  FFN width is not where factorisation is lost, at any size this
  phase may test.

## 6. Family B — explicit digit-state machinery

Each feature is specified against `inf/inf_core.cor` as it stands:
`InfConfig`/`InfLayer` extensions, forward-pass hooks in
`inf_forward_chunk`, gradient paths through
`inf_backward_ce_masked`. All new parameters zero-initialised
(§3), so every B arm starts from s2400's exact function.

### B1 — Place-class embeddings (place as an input feature, inside the model)

- **Change:** a learned table of 5 place classes × D —
  {ones, tens, hundreds, thousands-and-beyond, non-digit} =
  **2,560 params** — added to the token embedding whenever the
  token is a digit, the class computed from the token stream
  itself (distance from the end of the current digit run; the
  trainer and server both see raw token ids, digit tokens are
  ids 48–57, so the class is a deterministic function of the
  sequence — no text change, no notation change, R0 rendering
  untouched).
- **Hypothesis:** R1 tests place as *text*; B1 tests place as
  *architecture* — if the model is handed place as a feature at
  the embedding, the state no longer has to infer it from
  position, and a factorised code can form on the same data.
- **Probe prediction:** the strongest factorisation prediction in
  the phase: tens marginal at numlast ≥ 0.60 at ≥1 layer, because
  the tens/ones distinction is now linearly present in the input
  geometry from step 0; per-format pooled gap ≤ 0.15.
- **Cost:** +2,560 params (0.01%); artefact and RAM unchanged in
  any material sense; the class computation is O(1) per token.
- **Kill criterion:** tens stays < 0.35 despite place being an
  input feature → the failure is not place *information* at all;
  it is what training does with it — suspicion moves decisively
  to Family C, and B2 is deprioritised behind C1.

### B2 — The column register (a dedicated digit-state channel in the delta layers)

- **Change:** each delta-rule layer gains a low-rank **register**
  vector r (D-wide), updated *only at digit tokens*:
  r ← g ⊙ r + (1 − g) ⊙ B(A·x), with A: D→64, B: 64→D learned,
  gate g from the layer's existing decay machinery; r is added to
  the residual stream at every position and **reset at digit-run
  boundaries** (first non-digit after a run). ≈65,600 params per
  delta layer, **≈197K total (+1.0%)**; state +512 floats per
  delta layer.
- **Hypothesis:** the pair code forms because digit state must
  compete with all other key–value traffic in S; a channel whose
  *only job* is the current number's columns — written at digits,
  read everywhere, cleared between numbers — gives place a home
  that general stream state does not.
- **Probe prediction:** tens decodable from r itself at ≥0.90
  after the tens token (the register is supervised by nothing but
  the main loss — if the channel is used, the variable will be
  there), and residual-stream tens marginal follows r's, not the
  other way round; asked/unasked asymmetry at the answer position
  shrinks.
- **Cost:** +1.0% params; one extra low-rank update per digit
  token in 3 layers — throughput impact small and measured;
  serving state +6 KB/stream.
- **Kill criterion:** tens not decodable from r (< 0.35) after the
  burst → the model does not use a dedicated channel even when
  given one; the binding constraint is the objective's indifference
  (Family C), and no further state machinery is designed until C
  has reported.

### B3 — Untied digit output head (free the input geometry from the output geometry)

- **Change:** the tied embedding (`logits = x · wte`) is kept for
  all tokens **except the ten digits**, which get a dedicated
  output matrix (10 × D = **5,120 params**, initialised from the
  corresponding `wte` rows so step-0 logits are unchanged).
- **Hypothesis:** WS1's largest weight delta was the tied `wte`
  (0.468): the same vectors must serve as digit *inputs* (where a
  factorised place geometry wants to live) and digit *outputs*
  (where the pair code is what gets read out). Tying forces one
  geometry to do both jobs; untying the digits lets the input
  side factorise without breaking the readout.
- **Probe prediction:** input-side (xin) tens marginal rises while
  output-side behaviour (fit) holds — the signature is a
  *decoupling*: probe geometry changes more than behaviour in the
  first burst.
- **Cost:** +5,120 params; serving artefact +~5 KB; no RAM or
  throughput effect of note.
- **Kill criterion:** neither probe geometry nor behaviour moves
  → the tie is not the constraint; B3 is recorded and the family
  closes (B1/B2 carry the machinery question).

## 7. Family C — objective-side levers (architecture-adjacent)

**The boundary, argued explicitly.** The stop rule froze the
*dataset*: the item pool, the item texts, the procedures, the
budgets. An objective-side change alters **what the loss pays for
on the identical items** — no item is added, removed, reworded or
re-weighted *as data*; the same sequences produce different
gradients because the model is scored on more of what it already
produces, or on structure already present in its targets. That is
a model change in the same sense that a new layer is: both are
decisions about the learner, not the curriculum. C1 and C2 stay
strictly inside that line. **C3 does not clearly stay inside it**
(it changes which items are batched together) and is flagged for
Andrei's ruling before it may run — if the ruling is that batch
composition is curriculum, C3 is struck from this phase and the
phase proceeds without it; nothing else here depends on C3.

### C1 — Auxiliary factorised heads (pay for the variable directly)

- **Change:** two small training-only heads (D → 10 each,
  **10,240 params, discarded at serving**) read the residual
  stream at numlast positions and are trained with cross-entropy
  to predict the number's **tens digit** and **ones digit** as
  separate targets, added to the main loss at weight λ=0.1 (one
  value, fixed in advance). The targets are computed mechanically
  from the item pool's own expected answers — the same numbers the
  traces already decompose — so no new data exists; the loss
  simply pays, explicitly, for a factorised readout at the exact
  position WS1 found the pair code.
- **Hypothesis:** the pair code is the loss's optimum, not the
  architecture's limit: nothing in the current objective is paid
  for keeping tens separately readable, so nothing does. Pay for
  it and the representation factorises — if the architecture can
  express it at all, which is what makes C1 the phase's cleanest
  architecture-vs-objective discriminator.
- **Probe prediction:** tens marginal at numlast ≥ 0.60 at the
  supervised layers' outputs, with the *unsupervised* check that
  matters: the factorisation must also appear at positions and
  formats the aux heads did not supervise (phrasing axes are the
  behavioural side of the same claim). A tens marginal that rises
  only where the head reads is a probe artefact and is scored as
  failure, not success.
- **Cost:** +10,240 training-only params (0 at serving); one
  extra masked CE over ≤3 positions per item — throughput impact
  <2%.
- **Kill criterion:** aux-head accuracy itself stays low (the
  information cannot be linearly read even when paid for) → the
  architecture genuinely cannot hold the variable at this scale,
  and Families A/B inherit the burden with that fact established.
  Or: head accuracy high, phrasing unmoved, off-position tens
  unmoved → the objective can buy a readout but not a
  representation; C1 is recorded as a negative result about
  auxiliary supervision, not retried at higher λ.

### C2 — Digit-token loss weighting (pay attention to the digits that carry place)

- **Change:** cross-entropy on digit tokens inside think-traces
  and answers is weighted ×3 (one value, fixed in advance);
  everything else — items, texts, targets, schedule — identical.
  **0 params.**
- **Hypothesis:** digit tokens are a small minority of loss
  positions, and the ones that carry place (the tens digit of a
  partial result) are a minority of those; the pair code survives
  because its errors are cheap. Re-pricing those positions makes
  the shallow solution expensive.
- **Probe prediction:** modest but real: tens marginal into the
  partial band (0.35–0.60) and trace-slip errors (the a1 residual
  class: `30 + 3 = 3..` → 37) falling in the failure classification,
  before any phrasing movement.
- **Cost:** 0 params, 0 artefact change; throughput unchanged.
- **Kill criterion:** no probe movement and no error-class shift →
  loss pricing at this granularity is exhausted; C2 is not
  retried at ×10 (that would be knob-turning, not diagnosis).

### C3 — Format-invariance consistency loss — FLAGGED, requires Andrei's ruling

- **Change (proposed):** items whose *same underlying operation*
  appears in two surface forms within the pool are batched as
  pairs, with a KL penalty between the two answer-position
  distributions. No new items; the pairing uses the pool's
  existing params keys.
- **Why flagged:** pairing changes batch composition — the sampler
  no longer draws items independently. Whether that is "the
  objective" (a regulariser over existing items) or "the
  curriculum" (a change to what is presented together) is
  genuinely ambiguous under the stop rule's wording, and the
  phase does not resolve ambiguities against itself. **C3 runs
  only on Andrei's explicit ruling that it is a model change.**
- **Hypothesis / prediction (if authorised):** the format-bound
  readout (pooled ~0.50 vs per-format ~1.00) is directly penalised
  for the first time; prediction: the pooled/per-format gap is
  the first readout to close (≤0.15), with phrasing 2 the
  behavioural beneficiary.
- **Cost:** 0 params; pairing halves effective batch diversity
  per step — noted, not hidden.
- **Kill criterion:** gap unmoved at equal budget → format-binding
  is not a consistency failure; or the ruling is no → the arm is
  struck, and its hypothesis is recorded as untested, not failed.

## 8. Sequence — under both verdicts, and the combination rule

**Combination rule (absolute):** never two levers in one burst. A
combination becomes a named arm only after both parents are
measured singly, and it is judged against the *better* parent, not
against R0. Burst winners are not promotions: any arm that clears
the lever bar + probe gate must re-prove at **gate scale** (the
2,400-step class, matched control alongside) before it can be
named the V2 shape (§9). The atomic ladder (carrying, borrowing,
composition — with its retention matrix) re-runs **only** on an
architecture that has passed both gates at gate scale; the ladder
itself, its sets and its bars are unchanged, and its re-run is a
new decision recorded in ATOMIC-COMPETENCE.md, not an automatic
consequence of this phase.

**If notation is NOT a lever (the expected entry):** order by
cost-per-bit-of-mechanism-evidence, cheapest and most targeted
first —

1. **A2a** (head geometry) — ~0 params, aimed at the exact store
   the variable must live in; its state-readout separates
   "cannot store" from "cannot use".
2. **C1** (auxiliary heads) — the architecture-vs-objective
   discriminator; its result routes everything after it.
3. **A1** (depth at constant params) — if A2a/C1 leave the
   mechanism ambiguous, more state transitions per token is the
   next structural degree of freedom.
4. **B1** (place embeddings) — the strongest machinery prediction;
   run after the objective question has a first answer, so its
   result is interpretable.
5. **B2** (column register) — the largest machinery change; only
   while B1/C1 leave "no home for the variable" alive.
6. **A3** (window), **B3** (untied digits) — cheap, narrower
   hypotheses; run in any later gap.
7. **A4** (wider MLP) — last and envelope-gated: diagnosis only,
   promotion only via §9.
   (C2 may run alongside any gap — it is 0-param and its readout
   is error-class, not mechanism — but still one-per-burst, never
   stacked. C3 only on Andrei's ruling, in the slot its ruling
   assigns.)

**If a notation arm IS a lever (R1 and/or R3 ≥15 points):** the
phase shrinks and re-aims — the question becomes whether the win
is the *notation* (a serving-time text change, which would be a
product decision for Andrei, with the model still pair-coded
underneath) or a genuinely factorised geometry the notation
unlocked (§7 of the investigation already probes R1's checkpoint
for exactly this). Sequence:

1. **B1** — can architecture internalise what the markers did
   externally? If B1 on plain digits reproduces the lever arm's
   matrix *and* factorises the probes, the fix is a model feature,
   not a notation the product must speak forever.
2. **C1** — does paying for factorisation consolidate the
   notation win into the representation (probes on the *winning
   notation's* checkpoint)?
3. Capacity arms (A2a, then A1) run only if B1+C1 leave the full
   matrix incomplete on the winning notation. A3/A4/B2/B3 stand
   down unless a specific failure names them.

**Either way:** the phase ends with a verdict document in this
file's place — per-arm matrix + probes, the killed arms with their
kill evidence, and the §9 recommendation confirmed or revised by
measurement. No arm's result reopens dataset work; that remains
Andrei's separate decision, informed by whatever this phase proves
about the learner.

## 9. The V2 shape question

**The frozen config's defence has expired on its own terms.**
V2-BEST-MODEL-BUILD.md §1 froze 19,692,080 params (L6/D512/H8/
MLP 1408/W128) because the diagnosis "convicted the data, not the
capacity", and required, for any later change, "gate evidence that
names capacity as the binding constraint". That evidence now
exists in kind: the gate ran on this config and failed; the atomic
programme fixed the data side properly (operations, traces that
compute, mastery gating) and the wall moved to representation; the
probes show *what* the config's state does with a fair chance —
it builds a pair code and no place variable. Freezing the shape
now would not be discipline; it would be ignoring the amendment
condition the freeze itself set.

**Recommendation.** The V2 shape is **the architecture phase's
probe-gated winner, defaulting to the frozen config if no arm
clears its gates** — with the centre of mass expected at the
frozen config's size class, because the phase's front-runners are
all ≈free: A2a −0.06%, A3 +0%, B1 +0.01%, B3 +0.03%, C1 +0% at
serving, A1 +0.72%, B2 +1.0%. Concretely:

- If a ≤+1% arm (or a combination of two such) clears the lever
  bar + probe gate at burst scale and re-proves at gate scale,
  **that shape is V2** — same ~19.7–19.9M class, ~20.6 MB int8
  class, envelope intact — and V2-BEST-MODEL-BUILD.md is amended
  to record it, with this phase's evidence as the amendment's
  basis.
- If only an envelope-breaking arm (A4 class, +12%+) clears the
  gates, the shape decision is **Andrei's, taken with the
  numbers**: the arm's measured lever size and factorisation
  evidence against the artefact/RAM cost, under the smallness
  amendment (scale is permitted when evidence calls for it; this
  is what "calls for it" would look like, in writing, in advance).
- If **no** arm clears its gates, the frozen config stands as V2's
  shape by default and the phase's verdict — that neither
  capacity, state machinery, nor the objective at this scale
  produces a place variable — goes to Andrei as the input to a
  different decision (from-scratch objective/data co-design at
  V2 scale is curriculum territory and stays his to open). The
  phase does not escalate itself into a scale run under any
  outcome.

**What measurement would change this recommendation:** a notation
arm winning ≥15 points *with factorised probes* on its checkpoint
would show the config was never the constraint — the freeze was
right for the wrong reason — and the recommendation reverts to
"frozen config, notation carries the fix", with B1 run once to
check the fix can be internalised. Conversely, A2a producing a
state-readout tens signal that no behavioural arm can use would
promote B2 (give the readable store a reader) ahead of A1 in §8's
order. The recommendation is a function of the measurements, and
the measurements that would change it are named here, before they
exist.

## 10. What this phase does NOT do

- **No scale run.** No 60M-token run, no from-scratch V2 run, no
  run whose budget class exceeds the gate run's (2,400 steps /
  3.63M tokens) — gate-scale *confirmations* of burst winners are
  inside that class by definition.
- **No curriculum changes.** No new items, families, phrasings,
  mixes or traces; no dataset is regenerated, supplemented or
  re-weighted as data. (C3 is the single flagged ambiguity and
  runs only on Andrei's ruling.)
- **No lineage movement.** Every checkpoint is EXPERIMENTAL;
  s2400 stands as the canonical head; nothing in this phase
  parents the atomic ladder, a release candidate, or V2.
- **No serving changes.** The preview keeps serving s90163 behind
  Seal; no arm's artefact is packaged, quantised for serving, or
  promoted. The int8/RAM figures above are envelope accounting,
  not a release rehearsal.
- **No claims.** A factorised probe is evidence about a
  representation, reported beside unedited generated samples and
  the full matrix — never as intelligence, per the standing
  reporting rule.

---

## Appendix — parameter and state arithmetic (from `inf_param_count` / `inf_state_bytes`, inf/inf_core.cor)

Per-layer base = D + 4D² + D + 3·D·MLP; delta layers add
2·D·H + 2·H; embeddings V·D + D (tied). Int8 estimates use the
release rehearsal's measured 1.047 B/param for the frozen config
(20,616,001 B at 19,692,080 params). Stream state is per served
stream (`inf_state_bytes`): delta layers H·HD²·4 B, window layers
2·W·D·4 B.

| Config | Params | Δ vs frozen | int8 ≈ | Stream state |
|---|---|---|---|---|
| Frozen (L6 D512 H8 MLP1408 W128) | 19,692,080 | — | 20.6 MB (measured) | 1,966,112 B |
| A1: L8 D512 H8 MLP896 W128 | 19,833,408 | +0.72% | 20.8 MB | 2,621,480 B |
| A2a: H4 (HD128) | 19,679,768 | −0.06% | 20.6 MB | 2,359,328 B |
| A2b: H16 (HD32) | 19,716,704 | +0.13% | 20.6 MB | 1,769,504 B |
| A3: W256 | 19,692,080 | 0 | 20.6 MB | 3,538,976 B |
| A4: MLP1664 | 22,051,376 | +12.0% | 23.1 MB | 1,966,112 B |
| B1: + place table (5×512) | +2,560 | +0.01% | — | — |
| B2: + register (≈65,600 × 3 delta layers) | +~197,000 | +1.0% | +0.2 MB | +6 KB |
| B3: + digit output matrix (10×512) | +5,120 | +0.03% | — | — |
| C1: + aux heads (2 × 512×10), training-only | +10,240 | 0 at serving | — | — |
| C2 / C3 | +0 | 0 | — | — |

*Design ends. The phase begins on the investigation's verdict,
recorded in REPRESENTATION-INVESTIGATION.md §9 — and not before.*

---

## Decision record — 2026-12-30 (Andrei, adopting Matei's recommendation in full, "Do it !" 10:23 GMT)

Two decisions, recorded here; they amend §7 (C3) and §8 (sequence) of
this document and govern the phase until superseded by a later record.

**1. Arm order.** The phase opens **C1 → B1 → B2 → A2a**, superseding
the sequence in §8; the remaining arms follow in the order those four
teach. Rationale: C1 is the sharpest discriminator — if tens factorises
under the auxiliary heads, the objective, not the architecture, was the
gap, and the fix costs zero serving parameters; B1 and B2 are the
structural-place arms, B2's column register being the strongest
mechanistic bet; A2a is demoted because the pair already fits in state
(joint value decoding 0.978 under the WS1 probes), so capacity is not
presumed to be the binding constraint.

**2. C3 ruling.** The format-invariance consistency loss (C3, §7) is
ruled a **model change** and is admitted to the phase. Guard: C3 may
only pair items already in the frozen pool — composition of existing
items is objective; authoring new items is dataset work and remains
stopped under the stop rule. The moment any arm needs newly authored
text, that arm stops.
