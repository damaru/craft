# Interface format (`.sci`)

Status: placeholder
Owner: M2 (modules, compile-time, interfaces)

Module interfaces are diffable text, one `key = value` per line, written by
M2 and read by every later milestone that imports a module.

What the spec already fixes:

- `spec/modules-and-tooling.md` §5 (interfaces and hashes): an interface
  records the exported names with their kinds, the module's identity and the
  source hash, so a stale interface is detected rather than trusted; the
  hash is SHA-256 (`spec/modules-and-tooling.md` §5).
- `spec/language.md` §11 and §3.3 (modules, `include`, search order, Q1,
  Q2, Q115).

M2 states the line grammar, the ordering rule (deterministic, so interfaces
diff cleanly) and the staleness check. This file is replaced by that text.
