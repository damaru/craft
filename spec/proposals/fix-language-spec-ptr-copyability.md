# Proposal: Make `ptr(T)` Copyable

Status: **Decided (Applied)**
Addresses: `spec/language.md` §4.2, §4.3b, §7.1, §9.8; `spec/examples/cat.sc`.

## Problem

§9.8 and §4.3b state that a type containing `ptr` is not `Copy`. However:
- `ptr(T)` has no ownership semantics, no drop behavior, and no aliasing guarantees (dereferencing it already requires `unsafe`).
- Making `ptr(T)` move-only breaks `spec/examples/cat.sc`: `const name: ptr u8 = argv[i];` is passed to `is_dash(name)`, `open_file(name)`, and `report(name)`. Under move semantics, the second use is E002.
- §7.1 defines `x[i]` via `Index` returning `V` by value (copy), which cannot work on `argv: slice(_, ptr u8)` if `ptr(u8)` is not `Copy`.

## Design Choices

There is no real trade-off here; marking `ptr(T)` non-copyable is a spec bug. Raw pointers are inert address values in safe code.

## Proposed Resolution

1. In §9.8 (`Copy`), change "A type that contains `own`, `gc` or `ptr` is not copyable" to "A type that contains `own` is not copyable" (and handle `gc` per `fix-language-spec-gc-aliasing-copy.md`).
2. In §4.3b (`Matching`), remove `ptr` from the list of non-copyable payload types.
3. Explicitly note in §4.2 that `ptr(T)` is `Copy` and has no drop semantics.