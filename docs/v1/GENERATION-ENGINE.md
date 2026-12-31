# GENERATION ENGINE — design (Density Engines Programme, engine 7)

_Programme: `DENSITY-ENGINES-PROGRAMME.md` §9, gate G-D6. Branch
`density/generation`. Status: EXPERIMENTAL. Nothing in this programme
promotes, deploys, or replaces any artefact; every output is a
candidate for the Ratchet Guardian, accepted by no one here._

## 1. What the engine is

A Cordon-native generator (`tools/density/generation.cor`) that
CONSTRUCTS weight blocks at load time from a compact seed artefact
(.gns) instead of reading stored blocks. The seed holds, per matrix,
truncated-SVD factors (A = U·Σ, B = Vᵀ); the generator rebuilds each
block as M̂ = A·B and writes a complete CINF checkpoint (FNV-1a
checksum recomputed) so the reconstructed model is judged by the
standard harness on capability — never on weight distance.

Two seed forms were fitted and measured (offline fit tool, scratch,
run-dir only — the same division of labour as the quantisation
programme's qtool.c):

- **svd** — per-matrix factors. Seed arrays: for each of the 6 layers,
  A (R×r) then B (r×C).
- **shared** — one stacked-Gram basis for all 6 layers plus per-layer
  coefficient matrices. The counter-design, measured at matched rank.

Factor storage inside the seed: f32, or int8 group-512 maxabs codes
(+ f32 scales; every byte counted in the seed size).

## 2. Why this design — the block statistics argued first

Measured on s90163 (19,692,080 params; per-class Gram spectra,
cyclic Jacobi, f64; full table in the results doc):

- Every matrix class is near-full-rank: participation ratios 112–263
  of a possible 512. There is no low-rank free lunch in this
  checkpoint.
- Cross-layer sharing is weak everywhere: a stacked shared basis at
  rank 256 captures only 0.32 of MLP-class energy and 0.61–0.67 of
  attention energy, against 0.82–0.97 for per-matrix bases of the
  same rank. The statistics disfavoured the shared design before any
  capability run; it was still measured once, at matched rank, so the
  design argument rests on capability evidence, not on spectra alone
  (results doc: shared r128 costs ΔNLL +3.09 vs svd r128's +0.19).
- A learned coordinate generator (the genweights.cor prior art) was
  not attempted in this stage: with spectra this flat, its address
  network would have to memorise ~the full information content of
  each block, and the stage's bounded budget went to the design the
  statistics supported.

## 3. Counting (programme §2, binding)

For every artefact the counts are reported separately:

- **generated parameters** — the parameters of the families the
  generator constructs (they exist because the parent training put
  them there; they are unique learned parameters, delivered by
  generation rather than storage);
- **stored parameters** — parameters physically present as themselves
  (the untouched remainder of the model, and inside the seed, the
  factor values);
- densities are given as (a) family level: generated params per seed
  byte; (b) whole-model: total unique params per total stored byte of
  the hybrid artefact (remainder stored FP32 unless stated), with the
  generated/stored split always beside it.

A generation artefact is claim type **(b) capability-preserving** —
never (a) lossless: the reconstructed blocks differ from the parent's
blocks, and only the battery + held-out loss may call that difference
free.

## 4. The .gns seed format

128-byte header: magic `GNS1`, then u32 fields — class id
(0 wq, 1 wk, 2 wv, 3 wo, 4 w1, 5 w3, 6 w2, 7 wte), shared flag, rank,
factor store bits (32 or 8), factor-array count, R, C, L. Then per
factor array: i64 count; if int8, i64 group count, group f32 scales,
code bytes (group = 512); else count × f32. The generator applies any
number of seeds to one source checkpoint in a single run (composition
mode), which is how the whole-model candidates are built.

## 5. Verification of the generator itself

- The generator's output for w1-svd-r128 (f32 factors) is **bit-exact**
  against the independent fit tool's reconstruction (0 differing
  floats; identical family RMSE 0.035581561176079295). For int8
  factors the outputs agree to ≤1 ulp (FMA contraction in the
  `-march=native` build); the Cordon output is the artefact of record.
- Every generated checkpoint carries a valid CINF checksum
  (v1-eval reports GATE0=0 on all candidates).
- A generator bug found by this cross-check (u8 arithmetic typed i32
  in the generated C++, corrupting negative f32 factor values) is
  recorded in the results doc; the two evaluations it invalidated
  were quarantined and re-run. The lesson generalises: any future
  Cordon tool reading binary floats should bind bytes to i64 lets
  first (the house idiom in `inf/inf_ckpt.cor`).

## 6. Non-goals honoured

No rung claims (100k/500k/1M params/byte) are made or implied: this
stage measures whether generation preserves function at ANY density
gain on real blocks. No generator training on evaluation material
(the fit reads only the parent checkpoint's weights). No acceptance:
candidates go to the Ratchet Guardian; the ledger line is the
Guardian's to write.
