#!/bin/sh
# Build the CPU llm-train app and the Craft tokenizer shard tool.
# Usage: sh examples/tensor/build_llm_train.sh [llm-train-output-path]
set -e
cd "$(dirname "$0")"
CRAFT=${CRAFT:-../../compiler/build/craft}
OUT=${1:-llm-train}
BUILD_DIR=${TMPDIR:-/tmp}/llm-train-build
TOK_BUILD_DIR=${TMPDIR:-/tmp}/make-tokens-build

rm -rf "$BUILD_DIR" "$TOK_BUILD_DIR"
"$CRAFT" build --target linux-x86_64 --release --build-dir "$BUILD_DIR" \
    llm-train.craft -o "$OUT"
"$CRAFT" build --target linux-x86_64 --release --build-dir "$TOK_BUILD_DIR" \
    make_tokens.craft -o make_tokens
rm -rf "$BUILD_DIR" "$TOK_BUILD_DIR"
echo "built $OUT and make_tokens"
