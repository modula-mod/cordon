# Foundation capability-first research battery

This branch extends Foundation PR #3 (base c038640275345045915bdc15884766b5507a5b1d).
It is a small, native, uncompressed research experiment, not a trained general-purpose Foundation release. It does not use a Pandora artifact, promotion registry or autonomous learner.

## Reproduce

From a clean checkout after `sh bootstrap/build.sh`:

```sh
./build/cordon build foundation/nn.cor foundation/ckpt.cor foundation/model.cor \
  foundation/train.cor foundation/infer.cor tools/foundation_capability.cor \
  -o build/foundation-capability
mkdir -p runs
./build/foundation-capability train runs/relational-v1 64 1500
./build/foundation-capability eval runs/relational-v1.1500.cfnd
```

The train command generates a deterministic 927-example training split and a 156-example development split. All three task forms for an unordered operand pair stay on the same side of the split; an explicit prompt-intersection check runs before any training. The test contains 52 addition, 52 subtraction and 52 context-given inverse-relation questions. Exact match means the generated answer and newline match the expected answer. Prompt tokens have zero loss weight; answer tokens and terminating newline have weight one. The test answers are used only by evaluation, never by optimizer updates. The initial test is developmental, not a sealed final audit. Do not claim broad generalization from this one task family.

Training uses a fixed seed (21), 2 layers, 4 attention heads, a byte vocabulary of 256, 64-token context, an untargeted dense FP32 Foundation model, AdamW, gradient clipping and a fixed schedule. Checkpoints include optimizer state and are written at 250-step intervals and completion. No checkpoint is promoted. This harness does not provide a resume CLI. The output prefix must be unique.

## Measured pilot (27 December 2026)

| Check | Result |
|---|---:|
| Native architecture | 100,160 trainable parameter slots (width 64) |
| Initial greedy exact match | 0/156 |
| Fresh-process load after 1,500 training steps | 6/156 |
| Addition | 0/52 |
| Subtraction | 3/52 |
| Context-given inverse relation | 3/52 |
| Final 50-step mean answer loss | 1.214886 |
| Train time, excluding evaluation | 35.870 s |

Local experiment checkpoint SHA-256:
`c6360b6941ea307a1282f4d43d0b2ab7d86e7de1329f621c3248c6e87348bb16`.
Data SHA-256 train:
`d9329052437afc3e4fb7b7ae9448b9248ad34c85dc1037b6df2a7fb98bb3e944`;
development:
`2044edd1edcaffec135a73c66bd178611702d684422dddaf18ec84a097af1fe1`.

These are weak results; neither reliable reasoning nor fluent natural language is established. A wider, longer arm is running separately. Before a larger model campaign, add train-fitted simple controls, diverse instruction tasks, real-corpus pretraining and fresh post-checkpoint challenge sets.

No binary, checkpoints, generated fixtures or experiment logs are committed.
