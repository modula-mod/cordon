#!/bin/bash
cd /workspace/cordon
for f in arm1a_sparse985 arm1b_sparse991 arm1c_sparse993 arm2a_vq_b64k16 arm2b_vq_b128k32 arm3a_noprior_tern arm3b_prior_tern; do
  ( echo "=== $f"; ./exp100/eval_tool exp100/$f.cmodel datasets/eval/heldout.txt "The " ) > exp100/evals/$f.txt 2>&1 &
done
for f in base_8b base_4bh base_2b base_1b; do
  ( echo "=== $f"; ./exp100/eval_cpak exp100/$f.cpak datasets/eval/heldout.txt "The " ) > exp100/evals/$f.txt 2>&1 &
done
wait
echo ALLDONE
