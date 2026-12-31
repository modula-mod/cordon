# Stage 2 corpus manifest — seal record

Design: docs/v1/SYMBOLIC-CONTROLLER-S2.md. Generator:
tools/controller/stage2_gen.cor (Cordon; expected answers
computed by the Stage 1 symbolic executor at generation time).
This manifest is committed BEFORE any training run uses the
widened material; the held-out hash below is the set's seal.

## Files (run artefacts, /root/cordon-diagnosis/runs/ctrl2/items/)

| file | items | sha256 |
|---|---|---|
| wide.tsv (widened training material, bank A) | 576 | 29206948e8ccd78e72b0863f2f5941643dc6f15f44c3643128531e654e46d2d5 |
| train-all.tsv (frozen pool 180 + wide 576) | 756 | (concatenation of /root/mind-runs/repr/train-r0.tsv and wide.tsv, in that order) |
| heldout.tsv (held-out variant set, bank B) | 240 | 7c8d93635896b965c05b7bfb30f6d34ac7e183f6aacd4a130536b37c494fbadf |

## Grammar

Per operation (12): bank A has 4 surface templates, bank B has
3. Training draws 48 items per operation from bank A (LCG seed
602311); the held-out set draws 20 per operation from bank B
(LCG seed 917431). Template banks and operand streams are
disjoint by construction. Exact-prompt overlap checks, run
before the seal: wide vs heldout 0; wide vs sealed phr1+phr2 0;
heldout vs sealed phr1+phr2 0.

## Label verification (Stage 1 discipline)

Labels derived mechanically by the controller's labels
subcommand and verified by execution: train-all 756/756
reproduced, 0 mismatches; heldout 240/240 reproduced,
0 mismatches. Coverage: all 12 operations labelled (Stage 1:
4). BAR-S2-LABELS: PASS.

## Pre-seal correction (recorded)

The first generated held-out file failed label verification on
7 phr_worth items: bank-B template 2 named the digit before the
number, and the Stage 1 derivation reads the digit from the
second prompt span. The template was reworded to name the
number first and the set regenerated BEFORE the seal and
before any training; the training file was byte-identical
across the regeneration (bank A untouched). The failed file
was never trained on and never sealed.
