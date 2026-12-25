# Plan: Unified Thread-Sharded `InternPool` (Types, Comptime Values, Strings)

Status: **Proposed** (long-term compiler architecture for the self-hosted / parallel compiler).
Relates: `refs/zig/src/InternPool.zig`, `compiler/src/base/intern.h`, `compiler/src/sema/tyintern.h`, `compiler/src/ct/value.h`.
Motivation: Craft currently maintains separate interners and heap/arena representations for identifier strings (`Interner`), semantic types (`TyCtx`), and compile-time values (`CtVal`). Type equality, substitution, and comptime value comparison require pointer chasing and recursive structural checks, and parallel semantic analysis cannot share a single `Sema` safely. Unifying all three into a Zig-style sharded `InternPool` turns equality into O(1) integer comparison and unlocks lock-free multi-threaded semantic analysis.

---

## 1. Core Representation (`InternIdx = u32`)

- Every **string**, **type**, and **compile-time constant value** in a compilation is assigned a unique 32-bit `InternIdx`.
- **Well-known indices** (`0..N`) are reserved at fixed constants for primitives (`i8`..`u128`, `f32`, `f64`, `bool`, `char`, `str`, `void`, `true`, `false`, `0`, `1`), requiring zero lookup or allocation.
- **Storage layout** (SoA):
  - `tags: []ItemTag` (`u8` — `String`, `IntType`, `StructType`, `SliceType`, `IntVal`, `StructVal`, `ArrayVal`, ...)
  - `data: []u32` (inline payload or index into `extra: []u32`)
  - `extra: []u32` (flat payload for composite types, generic args, struct field values, big ints)
  - `string_bytes: []u8` (contiguous deduplicated string storage)

---

## 2. Key Wins

1. **O(1) Type & Value Equality**: `ty_eq(a, b)` and `ct_val_eq(a, b)` reduce to `a == b` (single 32-bit compare).
2. **Compact Caching & Deduplication**: Generic instantiations (`Vec(i32)`, `Option(Span)`), `sattab` keys, and `mono` keys hash and compare 32-bit `InternIdx` arrays directly instead of deep `Type *` trees.
3. **Thread-Sharded Parallel Sema**:
   - Partition the `InternPool` into power-of-two `shards[]` plus per-worker `locals[]` (encoding `tid` in the high bits of `InternIdx`, matching `refs/zig/src/InternPool.zig`).
   - Worker threads intern types and comptime values concurrently without a global mutex.

---

## 3. Adoption Path

1. **C11 compiler (incremental)**: Unify `TyCtx` and `ConstTerm` interning behind 32-bit `TyId` handles first to eliminate redundant `Type` allocations and speed up `tyops_unify`/`sattab`.
2. **Self-hosted compiler**: Build the full unified, thread-sharded `InternPool` covering strings, types, and comptime values from the start.
