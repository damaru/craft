#!/bin/sh
# Download the GPT-2 124M checkpoint, tokenizer, and debug state used by
# examples/llm/llm.craft and examples/llm/llm_cuda.craft.
#
# Usage: sh examples/llm/download_model.sh [target-dir]
# Default target: refs/llm.c/model
set -e
cd "$(dirname "$0")/../.."
DIR=${1:-refs/llm.c/model}
BASE_URL="https://huggingface.co/datasets/karpathy/llmc-starter-pack/resolve/main"
FILES="gpt2_124M.bin gpt2_tokenizer.bin gpt2_124M_debug_state.bin"

mkdir -p "$DIR"
for f in $FILES; do
    out="$DIR/$f"
    if [ -s "$out" ]; then
        echo "$out exists, skipping"
        continue
    fi
    echo "downloading $f -> $out"
    curl -fL --retry 3 -o "$out.tmp" "$BASE_URL/$f?download=true"
    mv "$out.tmp" "$out"
done
echo "model files ready in $DIR"
