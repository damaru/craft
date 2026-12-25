# Plan: Data-Oriented SoA & 32-bit Index AST / IR

Status: **Proposed** (target architecture for `libcraft_syntax` and the self-hosted Craft compiler).
Relates: `docs/plans/syntax-lib-and-dyn-vm.md`, `refs/zig/lib/std/zig/Ast.zig`, `refs/zig/lib/std/zig/Zir.zig`.
Motivation: Craft's current C11 compiler represents AST nodes (`Node`) and HIR nodes (`HirExpr`, `HirStmt`, `HirDef`) as 64-bit pointer-linked AoS structs (~128–200+ bytes each, 16-byte aligned in an arena). Adopting Zig's Struct-of-Arrays (SoA) + 32-bit index + flat `extra_data` layout in the self-hosted `libcraft_syntax` library and future untyped IR will reduce frontend memory by **5–8×**, improve cache locality, and make IRs directly serializable to disk.

---

## 1. Zero-Copy SoA Token Stream (`TokenList`)

Mirroring `refs/zig/lib/std/zig/Ast.zig`:
- Store tokens in two parallel contiguous arrays:
  - `tags: []TokenTag` (`u8`, 1 byte per token)
  - `starts: []u32` (byte offset into `source`, 4 bytes per token)
- **Total cost: 5 bytes per token** (vs. 32–40 bytes in pointer/span-based token structs).
- No end offsets or duplicated string buffers: token text is re-sliced from `source[start..]` on demand (only needed for identifiers/literals and diagnostics).

---

## 2. Compact SoA AST (`NodeList` + `extra_data`)

- Represent every AST node as:
  - `tags: []NodeTag` (`u8`)
  - `main_tokens: []u32` (`TokenIndex`)
  - `data: []NodeData` (two `u32` fields: `{ lhs: u32, rhs: u32 }`, 8 bytes)
- **Total cost: 13 bytes per AST node** (vs. ~128+ bytes today — **~10× smaller**).
- Sentinel 32-bit optionals: `OptNodeIdx = u32` with `NONE = 0xFFFFFFFF` (4 bytes, zero tag padding).
- Variable-length children (call arguments, parameter lists, block statements, struct fields) are stored sequentially in a single flat `extra_data: []u32` array, referenced by `(start: u32, len: u32)` or a fixed-layout struct index in `extra_data`.

---

## 3. Flat Serializable Untyped IR (CIR, analogous to Zig's ZIR)

- Lower AST → compact, untyped, position-independent **CIR** (`instructions` SoA + `string_bytes: []u8` + `extra: []u32`).
- **Discard AST, tokens, and source bytes immediately** after CIR generation (re-parsing source only on the cold error-reporting path).
- **Direct disk caching**: CIR is a flat header + 3 byte slices, so caching to `~/.cache/craft/` is a direct `write`/`mmap` with zero serialization/parsing overhead.

---

## 4. Adoption Path

1. Implement SoA `TokenList` + `NodeList` + `extra_data` directly in the Craft-written `libcraft_syntax` module (`docs/plans/syntax-lib-and-dyn-vm.md`) from day one, verified against the existing C11 parser via the oracle test rig.
2. Add flat binary CIR lowering as the frontend boundary of the self-hosted compiler.
