# Arm A2a — head geometry: H8/HD64 → H4/HD128

Model Architecture Phase, arm A2a (`docs/v1/MODEL-ARCHITECTURE-PHASE.md`
§5 arm A2, reshape case §3). Fourth and final arm of the adopted order
C1 → B1 → B2 → A2a (Andrei, 2026-12-30 10:23). This file is the
protocol commit: the arm as built, the array-copy audit required by
Andrei's 2026-12-30 20:41 directive, the transplant evidence, and the
pre-registered judgement. The results section (§7) is filled by the
results commit after the burst. Checkpoint EXPERIMENTAL; canonical
lineage unmoved (s2400); nothing here is a serving candidate.

## 1. The arm as built

`reshapea2a` / `bursta2a` / `probea2a` in `tools/ace/ace_model.cor`;
`actdumpa2a` in `tools/mind/mind_probe.cor`. H is a view over the
D×D projections: `wq/wk/wv/wo`, the MLP and the embeddings are
untouched by the reshape (verified bit-for-bit, §3). Only the
per-head gate vectors of the three delta layers (l ∈ {0, 2, 4}) are
re-sized — `w_decay`, `w_beta` [D×H] and `b_decay`, `b_beta` [H] —
and re-initialised by merging parent heads. Per-head delta state
grows 64×64 → 128×128 (state per delta layer 32,768 → 65,536
floats; total stream state 2,359,328 B). Parameters 19,692,080 →
**19,679,768** (−12,312, −0.06%, the phase doc's figure). CINF is
cfg-driven (H is stored in the header; layers, RoPE and state are
allocated from cfg on load), so the reshaped checkpoint is
self-describing and needs no sidecar — unlike B1's `place.bin` and
B2's `reg.bin`.

## 2. Amendments (named before the burst)

1. **Merge rule: pairwise mean in logit space.** New head h′ covers
   parent heads 2h′ and 2h′+1; every merged gate entry is the
   arithmetic mean of the two parent entries (the vectors parameterise
   sigmoid logits, so the mean is taken where they live). For
   `b_decay` the parents are the ladder 1.0 + 3.5h/7, so the merged
   values are exactly the ladder midpoints. All other tensors are
   copied bit-for-bit.
2. **Gate Adam moments restart at zero.** The merged gates' m/v
   restart at exactly zero (12,312 of 19,692,080 values); every other
   moment is transplanted verbatim. A named, accepted discontinuity —
   the merged coordinates have no meaningful parent moments.
3. **Cfg-tolerant A2a readers.** `v1_read_model`
   (`one/v1/checkpoint.cor`) hard-requires the frozen V1 config,
   H == 8 included, and rejects an H=4 CINF outright ("incompatible
   CINF") — the reshape's first cold check caught this before any
   burst. A2a paths load through `ace_a2a_read_model` /
   `ace_a2a_moment` / `ace_probe_a2a` (ace) and `mind_a2a_read_model`
   (mind, via an explicit reader flag on the dump path), which keep
   every other `v1_read_model` check (L, D, V, W, MLP, tokenizer
   merges hash) and admit H ∈ {4, 8}. Stock paths are untouched and
   keep `v1_read_model`.

## 3. The array-copy audit (Andrei's precondition, 2026-12-30 20:41)

B2 found this runtime copies on nested-array assignment, and by that
mechanism B1's place table was invisible to its training forward —
B1 is therefore recorded in this phase as **INCONCLUSIVE**:
its end-state measurements stand as measured, its mechanism reading
is withdrawn, and it is not evidence against input-side approaches.
Before any A2a burst, every code path the intervention touches was
audited for the same failure mode, by reading and by experiment
(check tool `a2acheck`, uncommitted in the run dir on the B2 pattern;
artefacts under `/root/archphase-a2a/`).

**Code path.** A2a has no sidecar and no auxiliary installed state:
its parameters are entries of the checkpoint itself. The forward
reads the gate vectors directly from the model struct on every call
(`inf_forward_chunk` / `inf_bwd_chunk` index
`m.layers[l].w_decay[d*H+h]`, `b_decay[h]`, …), and
`inf_adamw_step` installs stepped tensors back into the persistent
model in place — the same path every stock burst trains through.
There is no lane-buffer installation step at which a component could
be silently dropped, and nothing in the burst installs the gates
anywhere else. The probe paths load the same checkpoint files the
burst froze.

**Extraction copies (the hazard, documented).** `a2acheck aliasdoc`
on s2400: extracting a flat field or a layer struct and then mutating
the model does not show through the extracted handle — assignment
copies. A2a's training and probe paths never rely on extracted-handle
mutation; where the audit itself perturbs parameters it writes
through the model struct path, and arrays passed as function
parameters alias (proven by the FD agreement below).

**Perturbation (liveness).** On the frozen H=4 checkpoint, pool
item 0, masked loss 4.09310282734088: a +0.05 perturbation of each
sampled gate entry moves the training loss — w_decay L0[0]
2.57×10⁻³, w_decay L0[last] 5.33×10⁻⁴, w_beta L2[1234] 4.40×10⁻⁴,
b_beta L4[2] 8.24×10⁻⁵, b_decay L4[1] 1.23×10⁻⁴, w_decay L2[999]
1.43×10⁻⁴. Minimum 8.24×10⁻⁵, all > 10⁻⁶: **live**. (The first
perturb run sampled w_beta at index 12345 — out of bounds at H=4,
where w_beta has 2,048 entries; the write landed outside the array
the forward reads and the loss was bit-identical. A check-tool
defect, fixed to an in-range index with a size guard; the w_beta
path is independently covered by FD at indices 7 and 2044.)

**Finite differences (gradient truth).** Central FD (h = 0.01, the
house 0.0625 convention) against the analytic gradients of the same
masked loss, 11 entries: worst relative error **0.0313** (bar 0.05)
— w_decay ×5 (worst 0.0263), w_beta ×2 (0.0179, 0.0313), b_decay ×2
(0.0008, 0.0214), b_beta ×1 (0.0007), wq control 0.0077. The
gradients flowing through the reshaped gate paths are the true
gradients of the training loss.

**Reshape verification.** `a2acheck verifyreshape` on
(s2400, ckpt/a2a-base): **total_mismatches = 0** — embeddings,
rms_final, all non-delta layers and all non-gate tensors of the
delta layers bit-for-bit; merged gates exactly the pairwise means;
gate moments exactly zero; moment tensors of untouched tensors
verbatim. The frozen base verifies against its own manifest.

**Remaining audit step (with the smoke burst).** The anti-B1
trajectory check: after a 25-step `bursta2a` smoke run, the frozen
gate tensors must differ from the reshape initialisation (delta
norm > 0). If they have not moved, the burst is hollow and the arm
stops there. Recorded in §7 with the burst evidence.

**Audit verdict: the intervention cannot be silently invalidated by
the array-copy mechanism.** Its parameters live in the checkpoint,
are read by the forward from the struct on every call, are stepped
in place by the optimiser, and demonstrably change the loss and
carry true gradients. The 800-step burst is authorised by this
audit, subject to the trajectory check.

## 4. Transplant evidence (before the burst)

- **Stock reproduction** (patched binary, stock `burst`, s2400,
  pool, 25 steps): window loss **1.8229961573286042**, manifest
  **c71ed96fd846b9e40af924a6ee78d8f250b90d098fb73b64bbbe496814b7d813**,
  cold_loss **0.36571483851665526** — bit-for-bit the values recorded
  by B1 and B2.
- **`bursta2a` ≡ `burstc1` at stock geometry**: a 1-step burst of
  each on s2400 (H=8) freezes byte-identical tensors — model.cinf
  `8ff9a12bfc4f89a354a1348c23d34ed8bf9a1a53491e8597b794b490238022fe`,
  m.cinf `36004c0467b405617b2378b41bdd2dd56e67a9726686b92fc2511cd2ef577579`,
  v.cinf `2ba36f6a1636ebd7250c68caee065acd17e63b26176593afff5b47ba8028ba71`
  (the manifests differ only by the cursor label). The A2a burst is
  the C1 burst machinery; geometry enters only through the reshaped
  checkpoint.

## 5. Protocol (identical to C1/B1/B2)

Base s2400 (step 2400, manifest-verified). Source for the burst:
`ckpt/a2a-base`, the §1 reshape of s2400 (basestep 2400). Frozen
180-item pv pool (`/root/mind-runs/repr/train-r0.tsv`), composition
unchanged; no new items, no dataset work (standing stop order).
800 steps, LR 1.5e-4 constant, grad-accum 16, seed 501001, base
step 2400. C1 auxiliary tens/ones heads live at λ = 0.1 as the
representation guard (the phase's comparability condition).
Behavioural scoring by `probea2a` (the stock probe with the §2.3
reader) on the sealed sets; representation scoring by the WS1
pipeline on `actdumpa2a` dumps, plus the S-readout analysis the
phase doc registers for this arm.

## 6. Pre-registered judgement

Sharpened bars (carried from B1/B2, registered here before the
burst):

(i) **Guard.** The WS1 probe on the burst checkpoint must show
numlast tens ≥ 0.60 at ≥ 1 of L1–L3 with value ≥ 0.85 in the same
window. Factorisation surviving only deeper is a guard failure.

(ii) **Judgement surface.** The arm is judged at promptlast AND on
the full sealed behavioural matrix, never on probe geometry alone.

(iii) **Canary.** fit ≥ 58 and gen ≥ 55, with parts_missing the
canary family: winning phrasing by losing parts_missing is a fail.

**Headline.** phr1/phr2 against C1 (7/3), B1 as measured (10/8 —
mechanism inconclusive, §3), B2 (5/7); fit/gen against B2's 60/59,
the phase's best. This arm is neural-only; no hybrid (tool/AKI)
score is reported for it, and none may be read into it.

**Phase-doc A2 bars.** Registered prediction: if fewer, wider heads
help, the tens signal rises in the S readout first, the residual
follows (≥ 0.35), and behaviour follows the residual. Kill
criterion: S-readout tens in the chance band AND residual tens
< 0.35 at every layer kills A2 in both variants.

**Verdict language.** A WIN requires headline movement with the
guard and canary intact. Representation movement without behaviour
is NOT A WIN — that is the C1 and B2 lesson, registered in advance
so it cannot be renegotiated after the fact. Context the verdict
must address: B2 met every representation condition simultaneously
(in-window factorisation, a pure tens column readable 0.807/0.856
at promptlast, the phase's best fit/gen) and transfer still did not
move; the binding constraint identified by the phase is
question-conditioned selection of which place to read at the
decision position. A2a changes mixer head structure, not readout
selection; nothing in the phase singles it out as promising, and it
runs as registered to complete the adopted order.

**If A2a fails behaviourally**, the standing next step is Andrei's
(2026-12-30 20:41): an explicit learned operation selector coupled
to symbolic state and AKI — selection accuracy measured
independently from execution accuracy, the complete system tested
as a hybrid with neural-only and hybrid scores kept separate. That
system is NOT built by this arm; §7 records the handover precisely.

## 7. Results

Filled by the results commit, after the burst. Checkpoint
`/root/cordon-diagnosis/runs/archphase/ckpt/a2a` (EXPERIMENTAL;
lineage unmoved), manifest
`d2b3b1a976901c9438a47ddfc747d41d693ec111a051c5fb54b899c18ca33c26`,
cold_loss 0.0005147958824853775, final window loss
0.002898835549339877, aux tensacc/onesacc 1.0/1.0 at step 800.

**Trajectory check (the audit's remaining step): PASS.** After a
25-step smoke burst from `ckpt/a2a-base`, every gate tensor at every
delta layer had moved — w_decay sumsq 1.32–1.55×10⁻³ per layer,
w_beta 1.01–1.28×10⁻³, b_decay 2.0–5.5×10⁻⁶, b_beta 0.9–3.0×10⁻⁶;
total gate sumsq 7.78×10⁻³ > 0 (control wq L1 0.0965). The full
burst's step-25 line reproduced the smoke run's exactly
(loss 1.7303284338350378). One run-script defect, fixed in flight:
the fit/gen set files are `fit-r0.tsv` / `gen-r0.tsv` (not
`pvfit`/`pvgen`); those two probes were re-run on the frozen
checkpoint and are included below.

### 7.1 Unedited samples

Successes:

- fit, parts_missing — "14 = 10 + ___. What number belongs in the
  blank?" → `<|think|>The blank is the ones part of 14, which is
  4.<|answer|>4` ✓
- fit, assemble — "What number is 60 + 3?" → `<|think|>Add the
  parts: 60 + 3 = 63.. The number is 63.<|answer|>63` ✓
- phr1, worth — "In the number 91, how much is the 1 worth?" →
  `<|think|>Reading 91 by places, the ones digit is 1.<|answer|>1` ✓
- phr1, howmany — "How many ones are there in 86?" →
  `<|think|>Reading 76 by places, the ones digit is 6.<|answer|>6` ✓
  (the answer is right; the trace names the wrong number — quoted
  as generated)

Failures:

- phr1, words — "Write sixty-two in digits." → `<|think|>Reading
  74 by places, the tens digit is 7.<|answer|>7` (expected 62;
  the same failure B2 recorded on this item)
- phr1, howmany — "How many tens are there in 45?" →
  `<|think|>Add the parts: single part. The number is
  40.<|answer|>40` (expected 4)
- phr1, compose — "A number has 6 tens and 8 ones. What is the
  number?" → `8` (expected 68)
- phr2, ten_more — "What number is ten more than 36?" →
  `<|think|>Add the parts: single part. The number is
  40.<|answer|>40` (expected 46)
- phr2, spell — "Spell the number 12 in words?" → `<|think|>Reading
  12 by places, the tens digit is 1.<|answer|>12` (expected twelve)
- gen, digit_at — "In the number 38, which digit is in the tens
  place?" → `8` (expected 3)
- gen, parts_missing — "34 = 30 + ___. What number belongs in the
  blank?" → `3` (expected 4; the run's one gen parts_missing miss)

### 7.2 Behavioural matrix (sealed sets, greedy)

| arm | fit | gen | phr1 | phr2 | carry | code fit/var |
|---|---|---|---|---|---|---|
| C1 | 59/60 | 57/60 | 7/60 | 3/60 | 0/60 | 0/15, 0/16 |
| B1 (as measured; mechanism inconclusive) | 56/60 | 54/60 | 10/60 | 8/60 | 0/60 | 0/15, 0/16 |
| B2 | 60/60 | 59/60 | 5/60 | 7/60 | 0/60 | 0/15, 0/16 |
| **A2a** | **60/60** | **56/60** | **10/60** | **8/60** | **0/60** | **0/15, 0/16** |

Families (A2a): fit perfect in every family (parts_missing 10/10);
gen — assemble 21/21, digit_at 15/17, digit_value 15/16,
parts_missing 5/6; phr1 — worth 6/12, howmany 4/12, compose 0/12,
expand 0/12, words 0/12; phr2 — left_over 3/10, first_digit 2/10,
trade 2/10, round 1/10, spell 0/10, ten_more 0/10.

### 7.3 Representation probes (WS1 pipeline, LOO nearest-centroid)

**Guard surface (numlast, xin).** Tens L1 0.311 / L2 **0.959** /
L3 **0.963** / L4 0.985 / L5 0.993, value 1.000 and ones 1.000 in
window. **Guard (i): PASS** — the strongest in-window factorisation
of the phase (C1 L3 0.693; B1 L3 0.470, guard failure; B2 L3
0.907). Tens-selective units (F > 10, numlast): L2 297, L3 298,
L4 343, L5 394 of 512.

**Decision position (promptlast, xin).** Tens L1 0.333 / L2
**0.741** / L3 **0.733** / L4 0.704 / L5 0.700 — the highest
promptlast tens of the phase (B2 0.637/0.633; s2400 baseline
0.389/0.263). Value ≈ 0.000–0.037 at every layer, as in all arms.
By format, the pooled figure is an average of two regimes:
digit_value tens L2 0.900 / L3 0.911 and parts_missing 0.967/0.967,
against **digit_at tens L2 0.378 / L3 0.367** (ones 0.800/0.822) —
when the question asks which digit sits in a place, the readout
defaults to the ones digit; when it asks a place's value or a
missing part, the tens readout is near-perfect. The split is the
phase's recurring signature, in its sharpest form.

**S readout (the phase doc's A2 surface; same estimator).** At
tenspos, S is a pure tens write in both geometries (tens 1.000,
ones 0.000 — mechanical). At numlast, A2a's wider per-head state
holds the operand pair far more decodably than the parent's:
tens **1.000** at L2 and L4 (s2400: 0.874 / 0.515), value
**0.722 / 0.837** (s2400: 0.007 / 0.059), ones 0.670 / 0.793
(s2400: 0.533 / 0.619). The registered A2 chain — tens rises in S
first, the residual follows (≥ 0.35), behaviour follows the
residual — fired on both representation links (S tens 1.000;
residual tens 0.959/0.963 at numlast, 0.741/0.733 at promptlast)
and did not carry behaviour with it.

### 7.4 Verdict (pre-registered language, §6)

- **Guard (i): PASS.** Numlast tens 0.959/0.963 at L2/L3 with
  value 1.000 in the same window.
- **Canary (iii): INTACT.** Fit 60 ≥ 58 with parts_missing 10/10;
  gen 56 ≥ 55 with parts_missing 5/6 — one gen item below B2's
  perfect 6/6, no family collapse of the B1 kind.
- **Headline: NOT A WIN.** Phrasing is the joint-best of the phase
  (10/8, tying B1-as-measured and above both conclusive arms,
  C1 7/3 and B2 5/7) and fit is perfect — but phrasing remains at
  10/60 and 8/60, inside the band every arm of this phase landed
  in; gen (56) is below B2's 59; carry and code are still exactly
  zero. The win bar was material transfer, and it did not occur.
- **Kill criterion: does not fire.** S-readout tens is 1.000, not
  the chance band, and residual tens reaches 0.993. A2 is not
  killed; it is not a transfer lever either.
- **Judgement surface (ii)** was applied throughout: the arm was
  judged at promptlast and on the full matrix, and its excellent
  probe geometry was not allowed to substitute for behaviour.

**What A2a rules in and out.** Ruled out: head geometry — per-head
state capacity and head count at fixed D — as the binding
constraint. A2a produced the phase's most decodable state (S value
0.72–0.84 at numlast, against the parent's ~0.01–0.06), its
strongest in-window factorisation, and its highest promptlast tens
marginal, and transfer stayed in the band. Ruled in, now tested
from four sides (objective C1, input B1 — inconclusive, state B2,
geometry A2a): the binding constraint is question-conditioned
selection of which place to read at the decision position. The
by-format split states it exactly: the tens variable is present
and decodable at the decision position; whether the model's own
readout uses it depends on the question's surface format, not its
meaning. With A2a the Model Architecture Phase is complete: no arm
moved transfer materially, so under the phase's own rule no arm
earns a V2 shape change, and the V2 shape defaults to the frozen
config. This arm is neural-only; no hybrid score is reported for
it, and none may be read into it.

### 7.5 Handover — the selector programme (not built here)

Per Andrei's directive of 2026-12-30 20:41, the standing next step
after this arm is an **explicit learned operation selector coupled
to symbolic state and AKI**:

- the network's task becomes selecting the operation (and its
  operands) — place-value readout, carrying, borrowing, comparison,
  chaining — while the selected operation executes symbolically
  through AKI against explicit state;
- **selection accuracy is measured independently from execution
  accuracy**: a run reports how often the right operation was
  chosen, separately from whether the executed answer was right;
- the complete system is then tested as a hybrid, with
  **neural-only and hybrid scores always reported separately** —
  a calculator's correctness must never be mistaken for the
  model's intelligence;
- the evidence this phase hands it: the operand pair is already
  held in a highly decodable form in the model's state (S readout,
  §7.3), the failure is concentrated in question-conditioned
  selection (§7.3 by-format split), and the frozen 180-item pool
  plus the sealed probe sets are the natural first selection
  benchmark — selection labels are derivable from the items'
  structures without new dataset work.

That system is not built by this arm; this section is its precise
handover record.

### 7.6 Artefacts

- Checkpoint: `/root/cordon-diagnosis/runs/archphase/ckpt/a2a`
  (EXPERIMENTAL), reshaped base `ckpt/a2a-base`, smoke `ckpt/a2a-smoke`.
- Run log: `logs/burst-a2a.log`; probe TSVs `results/a2a-*.tsv`;
  activation analysis `results/analysis-a2a.txt` (WS1) and
  `results/analysis-a2a-s.txt` (S readout); recovery record
  `RECOVERY-A2A.md`. Check tool `a2acheck` uncommitted under
  `/root/archphase-a2a/check/` (B2 pattern).
