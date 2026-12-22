#!/bin/sh
# Build examples/llm/llm_cuda.craft with the CUDA backend in cuda_kernels.cu.
# Usage: sh examples/llm/build_cuda.sh [output-path]
set -e
cd "$(dirname "$0")"
CUDA_HOME=${CUDA_HOME:-/opt/cuda}
CRAFT=${CRAFT:-../../compiler/build/craft}
OUT=${1:-llm_cuda}
BUILD_DIR=${TMPDIR:-/tmp}/llm-cuda-build
OBJ=${TMPDIR:-/tmp}/llm_cuda_kernels.$$.o

rm -rf "$BUILD_DIR"
"$CUDA_HOME/bin/nvcc" -O2 -std=c++17 -Xcompiler -fPIC -c cuda_kernels.cu -o "$OBJ"
"$CRAFT" build --target linux-x86_64 --release \
    --build-dir "$BUILD_DIR" \
    --ld-flag "$OBJ" \
    --ld-flag "-L$CUDA_HOME/lib64" \
    --ld-flag -lcudart --ld-flag -lcublas --ld-flag -lm --ld-flag -lstdc++ \
    --ld-flag "-Wl,-rpath,$CUDA_HOME/lib64" \
    llm_cuda.craft -o "$OUT"
rm -f "$OBJ"
echo "built $OUT"
