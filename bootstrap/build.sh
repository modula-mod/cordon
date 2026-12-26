#!/bin/sh
# Build Cordon from nothing and prove the self-hosting fixpoint.
# Usage: sh bootstrap/build.sh   (requires g++ or clang++, C++20)
set -e
cd "$(dirname "$0")/.."
CXX="${CXX:-g++}"
command -v "$CXX" >/dev/null 2>&1 || CXX=clang++
mkdir -p build
echo "== stage 0: bootstrap seed =="
"$CXX" -std=c++20 -O1 -o build/seed bootstrap/seed.cpp
echo "== stage 1: seed compiles the Cordon compiler =="
./build/seed compiler/cordon.cor build/stage1.cpp
"$CXX" -std=c++20 -O1 -o build/cordon-stage1 build/stage1.cpp
echo "== stage 2: the Cordon compiler compiles itself =="
./build/cordon-stage1 build compiler/cordon.cor -o build/cordon-stage2
echo "== stage 3: and again =="
./build/cordon-stage2 build compiler/cordon.cor -o build/cordon-stage3
echo "== fixpoint check =="
if cmp -s build/cordon-stage2.cpp build/cordon-stage3.cpp; then
    echo "FIXPOINT OK: stage2 and stage3 generated identical C++"
else
    echo "FIXPOINT FAILED: stage2/stage3 outputs differ" >&2
    exit 1
fi
cp build/cordon-stage3 build/cordon
echo "== done: build/cordon =="
./build/cordon version
