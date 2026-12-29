# Born-Compressed Calibration — Rung 3.5 (Pandora Adoption Mission)

Date: 2026-12-29. Branch: `cordon-one/first-useful`. Code: `one/bc/bc_quant.cor`,
`one/bc/bc_train.cor` (binary `build/bc-train`). Evidence logs:
`docs/v1/evidence/borncomp-*.log`. Run workspace: `/root/borncomp-ws` on the VPS.

This is a **calibration**, not the next model and not a scale run. It builds the
complete born-compressed training path and proves or refutes it at small scale,
so that the V2 learning gate (unchanged, running on its own track — untouched
by this work) is the only thing left between us and a compressed-from-birth
model.

## The design (explicit position on Andrei's checkpoint doctrine)

Variant **(a) — born-compressed-native**. There is no FP32 master anywhere in
the design. The canonical state between steps is:

- **Weights:** int8 codes, one f32 scale per 512-element block (max-abs/127).
- **Adam m:** int8 codes + per-block scales, deterministic round-to-nearest.
- **Adam v:** int8 codes of **sqrt(v)** + per-block scales (Adam divides by
  sqrt(v); relative precision is spent where the update uses it).

FP32 copies exist only as transient per-step scratch — dequantise, run the
unchanged V1 update (`v1_update` / `inf_adamw_step`), requantise, discard.
Scratch is workspace, like activation buffers: it is never state and never
written to a checkpoint. Every checkpoint figure in this report is therefore
the true artefact size, with nothing hidden in a footnote.

Resume is exact **by construction**, because every source of state is in the
checkpoint and every stochastic element is reproducible:

- the sampler is a pure function of step (V1 semantics, copied verbatim);
- the LR schedule is a pure function of step;
- stochastic rounding of weights uses a deterministic hash of
  (tensor id, element index, step) — there is no RNG state to lose;
- optimiser requantisation is deterministic.

Checkpoint files entropy-code the code bytes with the CDS canonical Huffman
machinery (`.bcq` format: header + per-tensor sections of scales + Huffman
payload). Checkpoints follow the durable rule: weights + optimiser + cursor,
SHA-256 manifest, cold reload-verified (the freeze re-reads the files and
requires exact tensor equality) before the pointer advances.

Accounting footnote, stated once: the quantised state carries 19,692,092
values vs `inf_param_count`'s 19,692,080 — the +12 are the size-1 decay/beta
arrays of the three kind-1 layers, which physically exist in `InfLayer` but
are excluded from the engine's parameter formula.

## Method

Paired runs, identical in everything except the training path:

- Config: the V1 19.69M config (L6, D512, V768, H8, W128, MLP1408).
- Data: the V1 slice — `library.cds` (49,563,683 tokens) + `prose-v1.cds` +
  `controls.cds`, hash-verified shards, V1 sampler, batch 2×128 tokens.
- Init: `inf_init_random` seed 20261229 for both arms; the BC arm quantises
  that init at step 0 (born on the grid — its natural starting artefact).
- 600 steps each; durable checkpoints every 150 steps.
- Capability: held-out NLL under the V1 verify protocol (2,048 tokens of
  `heldout.txt`, mean per-token NLL over 16 chunks) + the 50-item RC5 dev
  battery, greedy, mechanically graded.
- Conditions: shared VPS, `modula-agent-run` (3-core quota), OMP_NUM_THREADS=4,
  with the V2 gate track and Oasis track concurrently active. Throughput
  numbers are as-measured under that contention, for both arms equally.

## Results

### Kill/resume proof (component 2's requirement, and the doctrine's test)

The BC run was checkpointed at step 300; a separate process resumed from the
files alone and trained to 600. Against the uninterrupted run:

| Artefact @ step 600 | Uninterrupted | Kill/resume | Match |
|---|---|---|---|
| weights.bcq SHA-256 | `1767e319…` | `1767e319…` | **byte-identical** |
| optim-m.bcq SHA-256 | `25e12ea7…` | `25e12ea7…` | **byte-identical** |
| optim-v.bcq SHA-256 | `3af4c0ad…` | `3af4c0ad…` | **byte-identical** |
| Logged losses, steps 320–600 | — | — | identical at every logged step |

The only differing bytes in the checkpoint directories are `cursor.txt`
(cumulative wall/CPU legitimately differ) and its downstream manifest hash.
**Resume is exact. Variant (a) holds at calibration scale; no FP32 master
exists or is needed.**

### Paired run comparison

| Measure | FP32 path (current) | Born-compressed | Delta |
|---|---|---|---|
| Training throughput | 441.7 tok/s | 284.8 tok/s | −35.5% |
| Training peak RAM | 1,008 MiB | 1,014 MiB | parity (scratch-dominated) |
| Mean train loss, steps 320–600 (identical batches) | 4.647 | 4.949 | **+0.302** |
| Held-out NLL @600 (per token) | 4.926 | 5.432 | **+0.506 (+10.3%)** |
| RC5 dev battery @600 | 0/50 | 0/50 | floor — no signal (see below) |
| Serving weights artefact | 78,772,468 B | **21,175,145 B** | 3.72× smaller |
| Full checkpoint | 236,317,886 B | **57,766,034 B** | 4.09× smaller |
| Probe-process peak RAM | 384.5 MiB | 255.4 MiB | −129 MiB |

The battery is at floor for both arms by construction of the V1 sampler: the
supervised controls lane only enters at step ≥1024, beyond this calibration's
600 steps, so neither model had seen a single supervised answer example. The
battery carries no capability signal at this length; the loss and NLL rows
carry it, and they agree with each other.

**The honest capability finding:** at 600 steps the born-compressed model is
behind — +0.30 mean loss on identical batches, +0.51 held-out NLL — and the
gap grows over the run (matched-step delta: +0.003 @32, +0.12 @320, +0.48
@600 instantaneous), which points to a systematic per-step drag from the
quantised optimiser/weights rather than init noise. Whether that drag
saturates, persists, or compounds at V1 lengths (131k steps) is **not**
answered by this calibration. "No capability regression after compression"
is therefore **not yet evidenced** — it is the open question a longer paired
run must settle before the next model commits to born-compressed training.

### Component 1 — compressed dataset path

The trainer consumes `.cds` end-to-end: Huffman-coded blocks on disk, decoded
on demand per training window; the corpus is never materialised as text or as
a flat token array.

| Measure | CDS (compressed) | Raw-text path |
|---|---|---|
| Token production rate | 24,289,759 tok/s (Huffman decode) | 17,223,600 tok/s (BPE encode on the fly) |
| Data footprint in RAM | 177 MiB (archive open, streaming) | 576.5 MiB (flat token array of the same corpus) |

Correction to the Dataset-01 record: its **3× CPU claim does not reproduce
on this stack**. The primitive ratio is 1.41×, and both paths produce tokens
more than four orders of magnitude faster than the trainer consumes them
(~450 tok/s), so data preparation is an immeasurable share of training CPU
either way. The `.cds` path's real, measured wins are the 3.3× lower data
RAM footprint and having no tokenisation state in the training loop — not
CPU time.

### Component 2 — compressed optimiser state

Measured two ways, consistent with each other:

- On the FP32 arm's real step-600 states (optbench): 157,544,936 B raw →
  36,293,949 B (m 19,735,840 + v 16,558,109) = **4.34×**; relative L2 error
  m 0.76%, v 0.85%; encode 139 ms, decode 10 ms (in-process, hot caches).
- The BC arm's own step-600 checkpoint: m 19,720,827 B + v 16,869,570 B
  = 36,590,397 B = **4.31×** vs the same raw size.

Correction to the Dataset-01 record: its **22.4× does not reproduce** on
dense V1-scale Adam states. After int8 quantisation the code distribution
of trained m/v is too entropic for Huffman to squeeze past ~4.3×. The 22.4×
figure presumably came from a sparser state distribution (early training or
sparse-gradient regimes); it should not be quoted for this stack. What the
codec does deliver — 4.3× at <1% relative error, with bit-exact resumability
inside the BC scheme — is the verified foundation.

### Component 3 — born-compressed weights

- Serving artefact: **21,175,145 bytes** for 19,692,080 parameters
  (1.075 B/param after entropy coding; scales included) vs 78,772,468 B FP32.
- The served artefact is the training artefact: `weights.bcq` is written by
  the training freeze and read directly by the probe; there is no conversion
  step anywhere in the path.
- Costs, measured: −35.5% training throughput (dequantise/requantise of
  ~118M values per step) and the capability drag reported above. Training
  peak RAM is unchanged (scratch-dominated) — born-compressed is a storage
  and artefact doctrine at this scale, not a training-RAM one.

## Against Andrei's Cordon One V2 targets

| Target | Calibration result |
|---|---|
| ~20 MB serving weights | **21,175,145 B (20.2 MiB)** — in the target's class |
| <150 MB serving RAM | Not measured in the production server harness; the probe harness peaks at 255 MiB (BC) including tokeniser + battery scaffolding. **Unproven either way — do not quote.** |
| ≥1,000 training tok/s | **Not met as measured** (442 / 285 tok/s under a 3-core agent quota with two other tracks live). V1's Phase-3 record for this engine is 766 tok/s in dedicated conditions. |
| 10–20/50 strict neural reasoning | Battery at floor (0/50 both arms) — the calibration length precedes the supervised lane; no evidence yet. |
| No capability regression after compression | **Not evidenced — currently contradicted at 600 steps** (+0.51 NLL). The decisive test is a longer paired run. |

## Verdicts

- **Compressed dataset path — ADOPT.** Already the V1 path; now measured.
  Its value is RAM and hygiene, not the claimed CPU saving.
- **Compressed optimiser state — ADOPT WITH LIMITS.** 4.3× (not 22.4×),
  <1% relative error, and — inside the BC scheme — resumability is not
  merely preserved but bit-exact.
- **Born-compressed weights — ADOPT WITH LIMITS.** The artefact and resume
  story is proven (21.2 MB, byte-identical kill/resume, no FP32 master).
  The capability drag at 600 steps is real and growing; adopting it for the
  next model should be gated on a longer paired run (recommend ≥8,192 steps,
  past the supervised-lane threshold, so the battery also speaks) showing
  the NLL gap saturating rather than compounding.
- **The road is built.** What remains before a compressed-from-birth model
  is exactly what Andrei ruled: the V2 learning gate — plus the one longer
  paired run above, which this calibration defines but does not presume.
