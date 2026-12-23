#!/bin/sh
# Re-tokenize the Craft-facts dataset with the Craft tokenizer.
# Prerequisite: examples/tensor/make_tokens (built by build_llm_train.sh)
# Usage: run from the repository root or anywhere.
set -e
cd "$(dirname "$0")"
ROOT=$(cd ../../.. && pwd)
MAKE_TOKENS=${MAKE_TOKENS:-../make_tokens}
TOK=${TOKENIZER:-$ROOT/refs/llm.c/model/gpt2_tokenizer.bin}
"$MAKE_TOKENS" "$TOK" craft_facts.txt craft_facts.bin
"$MAKE_TOKENS" "$TOK" heldout_prompts.txt heldout_prompts.bin
"$MAKE_TOKENS" "$TOK" heldout_facts.txt heldout_facts.bin
