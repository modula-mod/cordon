#!/bin/bash
cd /workspace/cordon
for f in arm1a_sparse985 arm1b_sparse991 arm1c_sparse993; do
  ( echo "=== $f"; ./exp100/eval_tool exp100/$f.cmodel datasets/eval/heldout.txt "The " ) > exp100/evals/$f.txt 2>&1 &
done
for f in arm4a_prior_kd_tern arm4b_prior_kd_quin arm4c_extreme_kd_tern; do
  ./exp100/c100_decode exp100/$f.c100 exp100/$f.cmodel > exp100/evals/$f.decode.txt 2>&1
  ( echo "=== $f"; ./exp100/eval_tool exp100/$f.cmodel datasets/eval/heldout.txt "The " ) > exp100/evals/$f.txt 2>&1 &
done
wait
echo ALLDONE
