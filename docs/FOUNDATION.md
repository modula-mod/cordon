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

## BPE-768 / 4.72M protocol

Foundation loads a BPE merge table from a native `.cmodel` (v1 text or
v2 binary header) or from an exported `BPE-768` merges file. The
reproduction backbone is `V=768, L=6, D=256, H=8, MLP=640, S_max=128`
with RMSNorm, RoPE, SwiGLU, tied embeddings, AdamW, warmup + cosine
decay, gradient clipping, and OpenMP `parallel for` matmuls. Held-out
scoring uses `S=64` over 8 windows, 32 windows, or the full
`heldout.txt`. External unseen relational suites are TSV files.
Essence `distil` / `certify` run on the trained `CFND` checkpoint.

```sh
./build/cordon build foundation/*.cor essence/*.cor -o /tmp/cordon-foundation
/tmp/cordon-foundation config
/tmp/cordon-foundation bpe-train --data datasets/prepared/english-books.txt --merges 512 --out /tmp/bpe768.merges
/tmp/cordon-foundation train --tok /tmp/bpe768.merges --data datasets/prepared/english-books.txt --out /tmp/fd.cfnd
/tmp/cordon-foundation eval --ckpt /tmp/fd.cfnd --tok /tmp/bpe768.merges --data datasets/eval/heldout.txt --S 64 --windows 8
/tmp/cordon-foundation eval --ckpt /tmp/fd.cfnd --tok /tmp/bpe768.merges --S 64 --windows 32
/tmp/cordon-foundation eval --ckpt /tmp/fd.cfnd --tok /tmp/bpe768.merges --S 64 --windows 0
/tmp/cordon-foundation relate --ckpt /tmp/fd.cfnd --tok /tmp/bpe768.merges --tsv tests/relate_unseen.tsv
/tmp/cordon-foundation reason --ckpt /tmp/fd.cfnd --tok /tmp/bpe768.merges
/tmp/cordon-foundation distil --teacher /tmp/fd.cfnd --tok /tmp/bpe768.merges --out /tmp/ess.cfnd
/tmp/cordon-foundation certify --ckpt /tmp/fd.cfnd --tok /tmp/bpe768.merges
```

## Run

```sh
./build/cordon build foundation/*.cor essence/*.cor -o /tmp/cordon-foundation
/tmp/cordon-foundation synth
/tmp/cordon-foundation smoke
```
