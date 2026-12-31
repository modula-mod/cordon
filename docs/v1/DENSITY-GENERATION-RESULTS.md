# GENERATION ENGINE — results (Density Engines Programme, engine 7)

_Branch `density/generation`. Status: EXPERIMENTAL. All artefacts are
CANDIDATES for the Ratchet Guardian; nothing here is accepted,
promoted, or served. Parent checkpoint: s90163 (19,692,080 params),
sha256(model.cinf) `6cbe9fc77761bfa2002a0d80649eb5395a6734fc6af6ab2dbecca6569384fe38`.
Harness: the quantisation programme's — strict battery (v1-eval) +
held-out NLL probe (bc-train, step 90163). FP32 reference lines:
NLL 3.3222787414670156; battery neural 1/50 (think 1/50, assisted
9/50, workspace 18/50). Guardian tolerance (programme §8): battery
non-inferior AND held-out loss delta ≤ +0.05._

## 1. Block-family statistics (measured first, design argued from them)

Per-class Gram spectra (cyclic Jacobi, f64). PR = participation ratio.

| class | shape | PR | per-matrix energy capture r64/r128/r256 | shared-basis capture r128/r256 |
|---|---|---|---|---|
| wq | 512×512 | 157.9 | .493/.707/.920 | .359/.613 |
| wk | 512×512 | 166.9 | .492/.707/.921 | .358/.612 |
| wv | 512×512 | 159.5 | .533/.738/.930 | .372/.624 |
| wo | 512×512 | 111.6 | .654/.837/.965 | .440/.669 |
| w1 | 512×1408 | 242.3 | .378/.579/.816 | .187/.320 |
| w3 | 512×1408 | 262.7 | .378/.581/.817 | .183/.318 |
| w2 | 1408×512 | 242.7 | .402/.624/.859 | .188/.327 |

Every class is near-full-rank; cross-layer shared subspaces are weak
everywhere. The design consequences (per-matrix SVD factors as seeds;
shared basis measured once as the counter-design) are argued in
`GENERATION-ENGINE.md`.

## 2. Stage 1 — one family (w1: 6 × 512×1408 = 4,325,376 params)

| candidate | seed bytes | generated / seed byte | recon RMSE | held-out NLL | ΔNLL | battery neural |
|---|---|---|---|---|---|---|
| svd r256, f32 factors | 11,796,704 | 0.367 | 0.02352 | 3.3577 | +0.0354 | **1/50** |
| svd r128, f32 factors | 5,898,464 | 0.733 | 0.03558 | 3.5145 | +0.1922 | 0/50 |
| svd r128, int8 factors | 1,486,400 | 2.910 | 0.03559 | 3.5137 | +0.1914 | 0/50 |
| svd r64, f32 factors | 2,949,344 | 1.467 | 0.04328 | 4.3013 | +0.9790 | 0/50 |
| shared r128, f32 | 2,293,944 | 1.886 | 0.04659 | 6.4080 | +3.0858 | 0/50 |

Gate G-D6, first-stage form: **generation holds capability on a real
block family** — at rank 256 (Δ +0.035, battery non-inferior, full
FP32 score line reproduced). The cliff sits between r128 and r256.
The shared-basis design is refuted on capability (+3.09 at matched
rank), confirming the spectra. int8 factor storage is free in RMSE
(0.035582 → 0.035585 at r128) — the seed cost is the factors' count,
not their precision.

**Headline point** (stage 2): w1 svd r256 with int8 factors — seed
2,972,480 B, **1.4551 generated params per seed byte**, RMSE 0.023526,
NLL 3.3571538113696135 (**Δ +0.0349**), battery **1/50** with the full
FP32 line (1/1/9/18). Against storing the family itself in int8
(≈4,359,168 B at group-512), the seed is 1.47× smaller; against FP32
family bytes (17,301,504 B), 5.8× smaller.

## 3. Stage 2 — the boundary map (each family generated alone, r256 int8 factors)

| family | family params | seed bytes | gen/byte | recon RMSE | NLL | ΔNLL | battery | within tolerance? |
|---|---|---|---|---|---|---|---|---|
| w1 | 4,325,376 | 2,972,480 | 1.455 | 0.02353 | 3.3572 | +0.0349 | 1/50 | **YES** |
| w3 | 4,325,376 | 2,972,480 | 1.455 | 0.02381 | 3.3492 | +0.0269 | 0/50 | no — battery |
| w2 | 4,325,376 | 2,972,480 | 1.455 | 0.01496 | 3.3796 | +0.0574 | 0/50 | no — both, marginal |
| wo | 1,572,864 | 1,585,472 | 0.992 | 0.00761 | 3.3270 | +0.0047 | 1/50 | YES — but no density gain |
| wv | 1,572,864 | 1,585,472 | 0.992 | 0.01488 | 3.3164 | −0.0059 | 1/50 | YES — but no density gain |
| wq | 1,572,864 | 1,585,472 | 0.992 | 0.01464 | 3.3220 | −0.0003 | 0/50 | no — battery only |
| wk | 1,572,864 | 1,585,472 | 0.992 | 0.01456 | 3.3237 | +0.0014 | 0/50 | no — battery only |
| wte | 393,216 | 330,400 | 1.190 | 0.00943 | 3.7838 | +0.4616 | 1/50 | no — loss |
| wo r128 | 1,572,864 | 792,896 | 1.984 | 0.01642 | 3.3818 | +0.0596 | 0/50 | no — both, marginal |
| wte r128 | 393,216 | 165,280 | 2.379 | 0.01542 | 5.3706 | +2.0484 | 0/50 | no — collapse |

Reading of the map:

- **Weight RMSE does not predict capability cost.** wte has the
  lowest RMSE of any family (0.0094) and the worst ΔNLL (+0.46): the
  tied embedding is capability-critical at 100× lower weight error
  than the MLP blocks tolerate. w2's RMSE is 40% below w1's, yet its
  Δ is worse (+0.057 vs +0.035). This is the Eclipse lesson in weight
  space: a generator preserves what it is built and measured to
  preserve; spectral content is not function.
- **The battery is the coarse instrument the programme warned about.**
  wq and wk reconstruct with ΔNLL ≈ 0.000 yet flip the battery's
  single point (1/50 → 0/50). Both numbers are reported; the Guardian
  rule as registered (battery non-inferior AND Δ ≤ +0.05) marks them
  FAIL, and this doc does not soften that — but the Guardian should
  know the failure is one item at Δ≈0, not a capability collapse.
- **Square matrices give no density.** At the only survivable rank
  (256 of 512), a 512×512 family's factors cost ≈ the family's int8
  bytes (0.992 generated/byte). Generation only beats storage where
  the matrix is rectangular (512×1408: 1.455/byte) — and only w1 of
  the three MLP families passes both bars there.
- **wte must be stored.** No rank tried (128, 256) keeps the
  embedding's loss inside tolerance.

## 4. Composition — the whole-model candidate, and the distance to the band

All eight families generated at r256 int8 in one artefact:

- generated parameters: **19,660,800**; stored parameters: **31,280**
  (norms + kind-0 extras, FP32) — reported separately, always.
- stored bytes: seeds 15,589,728 + remainder FP32 125,120 + header/
  merges 4,148 = **15,718,996 B** → effective density **1.2528 unique
  params/byte**.
- capability: NLL 4.0278 (**Δ +0.7055**), battery **0/50**. **FAILS.**
  Errors compound across families — the composed Δ exceeds every
  single-family Δ and roughly their sum; the wte term (+0.46 alone)
  poisons the composition by itself.

The only whole-model hybrid from this programme inside tolerance is
w1-only generation (rest stored FP32): stored 64,443,444 B, **0.3056
params/byte**, Δ +0.0349, battery 1/50 — a 1.22× density improvement
over FP32 storage, and **below the already-served int8 artefact
(0.955 params/byte at Δ −0.0004)**. Composing w1-generation with int8
storage of the remainder (arithmetic estimate from the scale
programme's group-512 layout) gives ≈19.23 MB ≈ **1.02 params/byte**
at Δ +0.035 — a ~7% gain over served int8, bought with real loss.

**Distance to the 20–50 params/byte band: a factor of ~16–40×, and
the map shows no path.** The band would need seeds ~16–40× smaller
than the r256-int8 seeds at equal capability; every step in that
direction measured here (r128, r64, shared basis, wte at any rank)
costs +0.19 to +3.09 NLL. The trained blocks' information content —
participation ratios 112–263 of 512, flat spectra — is the wall:
there is no spectral cliff for a generator to exploit on this
checkpoint, and what capability the model has lives partly in the
spectral tail that truncation discards.

## 5. Unedited samples

Parent FP32 (served checkpoint, for reference):

```
PROMPT: Hello, how are you today?        → 55
PROMPT: What is the capital of France?   → 40
```

w1-r256-int8 generated model (Δ +0.0349, battery 1/50):

```
PROMPT: Hello, how are you today?        → 46
PROMPT: What is the capital of France?   → 56
PROMPT (neural-think): Hello, how are you today?
  → Membership is stated.<|answer|>.<|answer|>59        [identical to FP32]
PROMPT (neural-think): What is the capital of France?
  → 598 = 5 * 50 * 5 + 10.<|answer|>58                 [identical to FP32]
```

Composed all-r256-int8 model (Δ +0.7055, battery 0/50):

```
PROMPT: Hello, how are you today?        → " cat"
PROMPT: What is the capital of France?   → " i"
```

The parent's answers are themselves the known 1/50-model outputs;
the w1-generated model reproduces the parent's behaviour in kind and,
in think mode, verbatim. The composed model visibly degrades to
fragments. Both are shown because the samples, not the ratios, are
what "capability preserved" means.

## 6. Generator verification & the bug the cross-check caught

- Cordon generator vs independent fit tool, w1-svd-r128 f32 factors:
  **bit-exact** (0 differing floats, identical RMSE). int8 factors:
  agreement ≤1 ulp (FMA contraction); the Cordon output is the
  artefact of record. All generated checkpoints pass the harness
  checksum gate (GATE0=0).
- Bug found by that cross-check: the first generator build read f32
  seed values with inline u8 arithmetic, which the generated C++
  types as i32 — every negative factor value (half of them) decoded
  as a denormal. The int8 path was unaffected (small positive
  values), which is why the first int8 number was right and the f32
  numbers were rubble (NLL ≈ 6.9–7.1). Fixed with the house i64-bind
  idiom (`inf/inf_ckpt.cor`); the two invalidated evaluations were
  quarantined (`scores-invalid-f32bug.txt` in the run dir) and
  re-run; the re-run int8 NLL reproduced bit-identically.

## 7. Verdict

Generation is **a real lever with a low ceiling on this checkpoint —
not a mirage, and not a road to the ladder's high rungs.**

Real: on the w1 family it delivers 4,325,376 parameters from a
2,972,480-byte seed (1.455 generated/byte) with ΔNLL +0.035 and the
battery intact — measured, reproducible, and produced by a
Cordon-native generator verified bit-exact against an independent
implementation. That is generation preserving function at a genuine
density gain, on real blocks, exactly what gate G-D6 asked this
stage to test.

Low ceiling: the gain exists only on rectangular MLP blocks, only at
half-rank, only with ~1 byte per factor value; the embedding cannot
be generated at any rank tried; square blocks gain nothing; and
composition compounds the damage past tolerance. Whole-model, the
best capability-preserving generation artefact (≈1.02 params/byte,
composed with int8 storage) barely exceeds plain int8 storage
(0.955) — because this checkpoint's weights are near-full-rank
noise-like objects whose function lives in their tail. A generator
can only compress what has structure; s90163's blocks, measured,
mostly don't. If a future checkpoint is TRAINED for generability
(low-rank structure imposed during training, embeddings excluded by
design), this engine and its map are the instrument to prove it.
On this checkpoint, the honest rung is ~1–1.5 params/byte, and the
20–50 band is not reachable by generation. No claim beyond that is
made.

Artefacts (candidates for the Ratchet Guardian): seeds + generated
checkpoints under `/root/cordon-diagnosis/runs/density-generation/`
(`fits/*.gns`, `gen-*.cinf`); scores in `scores.txt` / `probes.txt`;
recovery record `RECOVERY-DENSITY-GENERATION.md`.
