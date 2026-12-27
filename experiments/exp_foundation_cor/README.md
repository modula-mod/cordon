# Pure-`.cor` Foundation Teacher v1 and Cordon Essence v1

Verified results from the 100% pure-Cordon (`.cor`) Foundation engine, `foundation/fnd_core.cor` +
`foundation/fnd_cli.cor` (added in the same change, including the `substring(s, start, len)` fix at the
call sites that had passed an end index instead of a length). Compiled by the self-hosted Cordon compiler
(`sh bootstrap/build.sh`, then `./build/cordon build foundation/fnd_core.cor foundation/fnd_cli.cor -o /tmp/fnd_cli`).

Checkpoints use the `CFND` format (f32 weights + BPE-768 merge table).

## Results

| Model (100% pure `.cor`) | Params | Size | Held-out 32w (vs Trigram `4.0888`) | Full held-out | Unseen relations (240) | 12 reasoning probes | Gen speed | Eval peak RAM |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| `foundation_books.cfnd` (books pretrain) | 4,721,920 | 18,891,812 B | `3.7055` (`-0.383`) | `3.4980` | 0/240 | 0/12 | 52.9 tok/s | 309.3 MB |
| **Foundation Teacher v1** (`foundation_multitask_v2.cfnd`) | 4,721,920 | 18,891,812 B | **`3.7375`** (`-0.351`) | `3.5284` | **154/240 (64.17%)** | **3/12** exact, 6/12 top-5 | 53.2 tok/s | 309.0 MB |
| **Cordon Essence v1** (`essence_v1_student.cfnd`) | **1,301,920** | **5,211,812 B** | **`3.8980`** (`-0.191`) | `3.7378` | **154/240 (64.17%)** | 1/12 exact, 4/12 top-5 | **161.6 tok/s** | **138.6 MB** |

- Foundation Teacher v1: `V=768 L=6 D=256 H=8 MLP=640 S_max=128`. Relational breakdown: add `100/180`, mul `54/60`, Andrei `50+150=200` family `2/3`.
- Cordon Essence v1: `V=768 L=4 D=160 H=4 MLP=400 S_max=128`, 3.63x fewer parameters than the teacher. It beats trigram on 32w held-out loss and matches the teacher's `154/240` unseen relational accuracy (add `101/180`, mul `53/60`, Andrei `2/3`), at about 3.0x the generation speed and 2.2x less eval RAM.
- Re-verified on 2026-12-27 from a clean clone of `main`: rebuilding the `.cor` sources and re-running `eval` on all three checkpoints reproduces the recorded losses, reasoning and relational summaries exactly. (`eval_books.txt` was recorded before the `substring` fix, so its three `ANDREI_UNSEEN` detail lines show mis-split TSV fields; its summary lines are unaffected and match the re-run.)

## Commands

Run from the repository root. Data files: `datasets/prepared/english-books.txt`, `datasets/eval/heldout.txt`,
`experiments/exp_foundation/synth_train.txt`, `experiments/exp_foundation/synth_test_relations.tsv`.
Stage 1 reads the BPE-768 merge table from the fp32 `baseline_dense.cmodel`, which is excluded from this
repository (see `experiments/README.md`); later stages and `eval` take the tokenizer from the CFND checkpoint.

```bash
sh bootstrap/build.sh
./build/cordon build foundation/fnd_core.cor foundation/fnd_cli.cor -o /tmp/fnd_cli

# Stage 1: books pretraining -> foundation_books.cfnd
/tmp/fnd_cli train --tok <baseline_dense.cmodel> \
  --books datasets/prepared/english-books.txt --eval datasets/eval/heldout.txt \
  --L 6 --D 256 --H 8 --MLP 640 --S 64 --batch 16 --steps 2400 --warmup 120 \
  --lr 0.0015 --min-lr 0.00015 --wd 0.1 --dropout 0.1 --seed 42 \
  --out runs/foundation_books.cfnd > train_books.log 2>&1

# Stage 2: multitask fine-tune -> foundation_multitask_v2.cfnd (Foundation Teacher v1)
/tmp/fnd_cli train --init runs/foundation_books.cfnd \
  --books datasets/prepared/english-books.txt --eval datasets/eval/heldout.txt \
  --synth experiments/exp_foundation/synth_train.txt --synth-ratio 0.6 \
  --S 96 --batch 16 --steps 1500 --warmup 100 --lr 0.001 --min-lr 0.00005 \
  --wd 0.03 --dropout 0.03 --seed 42 \
  --out runs/foundation_multitask_v2.cfnd > train_multitask_v2.log 2>&1

# Essence v1 distillation from Foundation Teacher v1 -> essence_v1_student.cfnd
/tmp/fnd_cli distil --teacher runs/foundation_multitask_v2.cfnd \
  --books datasets/prepared/english-books.txt --eval datasets/eval/heldout.txt \
  --synth experiments/exp_foundation/synth_train.txt \
  --L 4 --D 160 --H 4 --MLP 400 --steps 1500 \
  --out runs/essence_v1_student.cfnd > distil_essence_v1.log 2>&1

# Evaluation (held-out loss, 12 reasoning probes, 240 unseen relational queries, keyed skills)
/tmp/fnd_cli eval runs/foundation_multitask_v2.cfnd datasets/eval/heldout.txt \
  --relations experiments/exp_foundation/synth_test_relations.tsv > eval_multitask_v2.txt
/tmp/fnd_cli eval runs/essence_v1_student.cfnd datasets/eval/heldout.txt \
  --relations experiments/exp_foundation/synth_test_relations.tsv > eval_essence_v1.txt
```

Stage 1 and 2 flags other than those listed are the CLI defaults. The distillation log does not record its
full flag set; the student architecture and 1,500 steps are taken from the log and the checkpoint header,
and the remaining distillation flags are the CLI defaults unless overridden. Training is not guaranteed to be
bit-exact across compilers, thread counts or hardware; the shipped logs, eval outputs and checkpoint are the reference.

## Files

| File | Contents |
|---|---|
| `train_books.log`, `eval_books.txt` | Stage 1 books pretraining log and evaluation. |
| `train_multitask_v2.log`, `eval_multitask_v2.txt` | Stage 2 multitask fine-tune log and evaluation (Foundation Teacher v1). |
| `distil_essence_v1.log`, `eval_essence_v1.txt` | Essence v1 distillation log and evaluation. |
| `essence_v1_student.cfnd` | Cordon Essence v1 student checkpoint (5,211,812 B). |
| `SHA256SUMS.txt` | SHA-256 of every file in this folder. Verify with `cd experiments/exp_foundation_cor && sha256sum -c SHA256SUMS.txt`. |

## Frozen Teacher v1 checkpoints (not in this repository)

The two 18,891,812 B teacher checkpoints are excluded to keep the repository small, following the
`experiments/README.md` convention of excluding raw fp32 checkpoints. Their SHA-256 hashes, from the frozen
Foundation Teacher v1 archive:

```
9871d565e71bcd26611b4fb357640d9e2f8f5b49288e1ec399e10d266d390eeb  foundation_books.cfnd
49ababaf17ff7a3191d3e4c695a574e5d92412aebc3bbecae3e7dd6713dada30  foundation_multitask_v2.cfnd
```
