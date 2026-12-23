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

Tokenization uses GPT-2 byte-level BPE in `examples/tensor/tokenizer.craft`:
byte ids from the token table, tiktoken-style lowest-rank merges, GPT-2
pre-tokenization, and `<|endoftext|>` mapped to the EOT token id. Shards were
regenerated with this canonical tokenizer; `Hello world` encodes to
`[15496, 995]`.
