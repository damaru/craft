#!/bin/sh
# Build examples/tensor/thin.craft with the CUDA backend in tensor_cuda.cu.
# Usage: sh examples/tensor/build_tensor.sh [output-path]
set -e
cd "$(dirname "$0")"
CUDA_HOME=${CUDA_HOME:-/opt/cuda}
CRAFT=${CRAFT:-../../compiler/build/craft}
OUT=${1:-thin}
BUILD_DIR=${TMPDIR:-/tmp}/thin-build
OBJ=${TMPDIR:-/tmp}/tensor_cuda.$$.o

rm -rf "$BUILD_DIR"
"$CUDA_HOME/bin/nvcc" -O2 -std=c++17 -Xcompiler -fPIC -c tensor_cuda.cu -o "$OBJ"
"$CRAFT" build --target linux-x86_64 --release \
    --build-dir "$BUILD_DIR" \
    --ld-flag "$OBJ" \
    --ld-flag "-L$CUDA_HOME/lib64" \
    --ld-flag -lcudart --ld-flag -lm --ld-flag -lstdc++ \
    --ld-flag "-Wl,-rpath,$CUDA_HOME/lib64" \
    thin.craft -o "$OUT"
rm -f "$OBJ"
echo "built $OUT"
