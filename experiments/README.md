# Cordon experiments and compressed model artifacts

Snapshot of the Cordon density-frontier experiments (`exp*` directories), copied on 2026-12-27.
Each folder holds the source (headers, trainers, evaluators), training logs, evaluation output and the
compressed model artifacts produced by that experiment. Compiled binaries are not included; build them
from source with the commands below.

All commands assume you are at the repository root, so the data paths
(`datasets/prepared/english-books.txt`, `datasets/eval/heldout.txt`) resolve.

## Folders

| Folder | Contents |
|---|---|
| `exp100/` | ~100 params/byte study on the MediumLM 4L/128w BPE-768 model (996,864 params): sparse, VQ and ternary/quinary prior + KD arms (`*.c100`), bit-width baselines (`base_{1b,2b,4bh,8b}.cpak`), codec/core headers, packer, VQ-EC, decoder and eval sources (`.cpp`, plus the `.cor` sources), Python eval helpers, shell eval runners, per-arm eval outputs in `evals/`, and `test50.cmodel.prov` provenance. |
| `exp1000/` | ~1,000+ params/byte study: self-contained `*.c1000` artifacts (BPE-768 and Byte-256 arms, including `armB3_11m_extreme_2000ppb.c1000` and the `ref_byte_highrank.c1000` reference), `c1000_common.hpp`, trainer, evaluator and byte-baseline sources. |
| `exp100m/` | ~100M logical-parameter models in ~100-220 KB (`model_100m_100kb.c1000`, `model_foundation{,_v2,_v3}.c1000`), `c1000_v2.hpp`, v2 trainer/evaluator, n-gram control, training logs and `eval_results.txt`. |
| `exp100k/` | ~100K params/byte arms (`arm1_bpe_ce_100k`, `arm2_bpe_kd_100k`, `arm3_byte_100k`, all `.c1000`), `c100k.hpp`, trainer/evaluator, logs and eval output. |
| `exp500k/` | C500 format: `pandora_500k.c500k` (23,330 bytes, 12,899,205,888 logical params, 552,902.10 params/byte, 32-token held-out loss 4.7875), `c500k.hpp`, trainer/evaluator, log, eval output and a contents dump. |
| `exp_foundation/` | Dense fp32 Foundation teacher and multitask fine-tuning: `foundation.hpp`, trainer/evaluator, synthetic relational data generator, `synth_train.txt`, `synth_test_relations.tsv`, logs and eval output. The fp32 checkpoints themselves are excluded (see below). |
| `exp_frontier/` | CFRONT 4-way Kronecker frontier sweep: `pandora_{1b,5b,10b,100b}.cfront` (~23.8-24.0 KB each; 1.10B, 5.40B, 10.76B and 114.71B params/byte; 32-token held-out loss 4.6042, 4.6517, 4.5421, 4.6062), `cfront.hpp`, trainer/evaluator, logs and eval output. |
| `baselines/` | `MANIFEST.md` and `SHA256SUMS` from the frozen 2026-12-27 exp100/exp1000 baseline archive. |

`SHA256SUMS.txt` lists SHA-256 hashes of every compressed artifact (`*.c100`, `*.c1000`, `*.c500k`, `*.cfront`, `*.cpak`).
Verify with `cd experiments && sha256sum -c SHA256SUMS.txt`.

## Reproducing C500 (`pandora_500k.c500k`)

```bash
# Evaluate (reads the artifact; optional flags: --prompts --reasoning --verify-equiv)
g++ -O3 -march=native -fopenmp experiments/exp500k/c500k_eval.cpp -o /tmp/c500k_eval
/tmp/c500k_eval experiments/exp500k/pandora_500k.c500k datasets/eval/heldout.txt --prompts --reasoning --verify-equiv

# Train (needs the fp32 Foundation teacher checkpoint, which is not in this repo)
g++ -O3 -march=native -fopenmp experiments/exp500k/c500k_train.cpp -o /tmp/c500k_train
/tmp/c500k_train --teacher <foundation_books.bin> --train datasets/prepared/english-books.txt \
  --eval datasets/eval/heldout.txt --out pandora_500k.c500k --steps 650 --batch 2 --qat-start 420 --lr 0.015
```

The recorded run used 650 steps, batch 2, qat_start 420, lr 0.015, kd 0.7 (see `exp500k/train_500k.log`).

## Reproducing CFRONT (`pandora_{1b,5b,10b,100b}.cfront`)

```bash
g++ -O3 -march=native -fopenmp experiments/exp_frontier/cfront_eval.cpp -o /tmp/cfront_eval
for r in 1b 5b 10b 100b; do
  /tmp/cfront_eval experiments/exp_frontier/pandora_$r.cfront datasets/eval/heldout.txt
done
```

Training (also needs the fp32 Foundation teacher checkpoint). All rungs: `--steps 1200 --qat-start 750 --batch 8 --lr 0.015 --kd 0.7`.

```bash
g++ -O3 -march=native -fopenmp experiments/exp_frontier/cfront_train.cpp -o /tmp/cfront_train
COMMON="--teacher <foundation_books.bin> --train datasets/prepared/english-books.txt --eval datasets/eval/heldout.txt --steps 1200 --qat-start 750 --batch 8 --lr 0.015 --kd 0.7"
# 1B rung is the default architecture: D = 32x16x24x30, MLP = 32x32x32x30
/tmp/cfront_train $COMMON --out pandora_1b.cfront
/tmp/cfront_train $COMMON --out pandora_5b.cfront   --d0 32 --d1 24 --d2 32 --d3 32 --m0 32 --m1 48 --m2 48 --m3 32
/tmp/cfront_train $COMMON --out pandora_10b.cfront  --d0 32 --d1 32 --d2 32 --d3 36 --m0 32 --m1 48 --m2 48 --m3 40
/tmp/cfront_train $COMMON --out pandora_100b.cfront --d0 32 --d1 48 --d2 56 --d3 48 --m0 32 --m1 64 --m2 64 --m3 64
```

The rung dimensions are taken from the `CFRONT ARCH` lines in `exp_frontier/train_*.log`. Training is not
guaranteed to be bit-exact across compilers, thread counts or hardware; the shipped artifacts and their
evaluation outputs are the reference.

Other evaluators follow the same pattern, e.g.
`g++ -O3 -march=native -fopenmp experiments/exp100m/c1000_eval_v2.cpp -o /tmp/c1000_eval_v2` then
`/tmp/c1000_eval_v2 experiments/exp100m/model_100m_100kb.c1000 datasets/eval/heldout.txt`.

## Excluded for repository hygiene

- Compiled ELF binaries (25) and `__pycache__/` (`eval_np.cpython-313.pyc`).
- Raw fp32 checkpoints larger than 2 MB:
  - `exp100/*.cmodel`: 12 files, the ten arm checkpoints plus `baseline_dense.cmodel` and `tok_ref.cmodel` (~7.98 MB each), and `test50.cmodel` (64.9 MB)
  - `exp1000/armA1_med_1000ppb.cmodel` (~7.98 MB)
  - `exp_foundation/foundation_books.bin`, `foundation_multitask.bin`, `foundation_multitask_v2.bin` (~18.9 MB each)
- No separate copies of the raw `english-books.txt` / `heldout.txt` corpus were added under `experiments/`; `datasets/prepared/english-books.txt` and `datasets/eval/heldout.txt` are already tracked in this repository.

Some sources contain absolute default paths under `/workspace/cordon/` (for example the trainers' default
`--teacher`, `--out` and data paths, `exp100/run_evals_par.sh`, and `exp100m/ngram_control.cpp`, which loads
the tokenizer from `exp100/baseline_dense.cmodel`). Override them with the CLI flags where available.
