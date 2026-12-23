#!/bin/sh
# Build examples/tensor/llm-train-cuda.craft with llm_train_cuda.cu (nvcc + cuBLAS).
# Usage: sh examples/tensor/build_llm_train_cuda.sh [output-path]
set -e
cd "$(dirname "$0")"
CUDA_HOME=${CUDA_HOME:-/opt/cuda}
CRAFT=${CRAFT:-../../compiler/build/craft}
OUT=${1:-llm-train-cuda}
BUILD_DIR=${TMPDIR:-/tmp}/llm-train-cuda-build
OBJ=${TMPDIR:-/tmp}/llm_train_cuda.$$.o

rm -rf "$BUILD_DIR"
"$CUDA_HOME/bin/nvcc" -O2 -std=c++17 -Xcompiler -fPIC -c llm_train_cuda.cu -o "$OBJ"
"$CRAFT" build --target linux-x86_64 --release \
    --build-dir "$BUILD_DIR" \
    --ld-flag "$OBJ" \
    --ld-flag "-L$CUDA_HOME/lib64" \
    --ld-flag -lcudart --ld-flag -lcublas --ld-flag -lm --ld-flag -lstdc++ \
    --ld-flag "-Wl,-rpath,$CUDA_HOME/lib64" \
    llm-train-cuda.craft -o "$OUT"
rm -f "$OBJ"
echo "built $OUT"
