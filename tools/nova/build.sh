#!/bin/sh
# Build the Cordon Nova generation tool with the repo toolchain.
# The tool is compiled with the standard V1 bundle (the same module set
# docs/v1/MEASUREMENTS.md records for the house V1 tools, and that
# tools/ace/ace_model.cor is built with), with tools/nova/nova_gen.cor
# as the final unit. Run from the repo root.
#   tools/nova/build.sh [cordon-binary] [output]
set -e
CORDON_BIN="${1:-build/cordon}"
OUT="${2:-build/nova-gen}"
BUNDLE="inf/inf_core.cor inf/inf_memory.cor inf/inf_ckpt.cor inf/inf_data.cor inf/inf_exec.cor inf/inf_collab.cor one/one_nodus.cor one/one_data.cor one/one_train.cor one/one_pointer.cor one/one_engine.cor one/one_server.cor one/one_rc5_data.cor dataset/cds_format.cor dataset/cds_import.cor dataset/cds_train.cor one/model01_inputs.cor one/v1/model.cor one/model01_curriculum.cor one/v1/checkpoint.cor"
# shellcheck disable=SC2086
"$CORDON_BIN" build $BUNDLE tools/nova/nova_gen.cor -o "$OUT"
echo "built $OUT"
