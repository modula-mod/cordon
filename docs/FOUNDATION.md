# Cordon Foundation and Cordon Essence

Cordon Foundation is the native multimodal backbone. Cordon Essence is the
distillation and certification path that compresses a Foundation checkpoint
into a smaller child. Both are written in Cordon (`.cor`) and compiled by
the self-hosted compiler.

## Layout

- `foundation/` — transformer, trainer, KV-cache generator, skill keys,
  synthetic data engine, modality codecs, CLI
- `essence/` — KL+CE distillation and the capability certification harness

## Backbone

Decoder-only transformer with RMSNorm, RoPE, SwiGLU, causal multi-head
attention, optional weight tying, AdamW, warmup + cosine decay, gradient
clipping, and binary `CFND` checkpoints.

The same backbone accepts text tokens and continuous image / audio / video
patches. Modality IDs: 0 text, 1 image, 2 audio, 3 video, 4+ custom.

## Skill keys

Domains are first-class keys: `core`, `cpp`, `recipes`, `relations`,
`chat`, `qa`, `image`, `audio`, `video`. Each key has an adapter embedding,
an unlock flag, and independent routing for train / audit / certify.

## Synthetic data engine

`foundation` CLI `synth` emits deterministic, verified datasets tagged by
skill key. Train and held-out splits use disjoint value ranges and are
checked for zero overlap. Relation families include `a+b=c`, symmetry,
inverses, and multi-hop chains.

## Essence

A smaller student is trained from a Foundation teacher with mixed CE and
teacher-label KL. Certification grades held-out loss against random,
unigram and bigram controls, generation probes, skill/instruction probes,
held-out relational deductions, peak RAM (`VmHWM`) and tokens/sec.

Smoke-scale numbers are substrate proofs, not capability claims.

## Run

```sh
./build/cordon build foundation/*.cor essence/*.cor -o /tmp/cordon-foundation
/tmp/cordon-foundation synth
/tmp/cordon-foundation smoke
```
