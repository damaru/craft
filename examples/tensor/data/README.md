# Craft-facts training dataset

Synthetic Q&A facts about Craft for the CPU/CUDA GPT-2 training examples.

- `craft_facts.txt` — training text (32 Q&A facts, `<|endoftext|>` separators)
- `craft_facts.bin` — tokenized llm.c shard (magic 20240520, version 1, u16 tokens)
- `heldout_prompts.txt` — prompt-only held-out questions
- `heldout_prompts.bin` — tokenized prompt-only shard
- `heldout_facts.txt` — held-out Q&A facts (answers present, not verbatim in training)
- `heldout_facts.bin` — tokenized held-out Q&A shard for loss evaluation

Tokenized with `examples/tensor/make_tokens.craft` + `tokenizer.craft`, which load
the same `gpt2_tokenizer.bin` decode table as `examples/llm`.

Rebuild shards:

```sh
sh examples/tensor/build_llm_train.sh          # builds llm-train + make_tokens
sh examples/tensor/data/rebuild.sh
```

The tokenizer's `encode` is greedy longest-match over the tokenizer decode
table because the checked-in `gpt2_tokenizer.bin` has no BPE merge-rank table
(see `examples/tensor/issues/003`). Decode is exact; tokenization is
consistent between training and generation.
