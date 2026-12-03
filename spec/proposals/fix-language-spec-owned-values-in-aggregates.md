# Proposal: Allow Extracting or Borrowing Owned Values in Aggregates

Status: **Decided (Choice A)**
Addresses: `spec/language.md` §4.3b, §13.1, Annex A (Q36, Q42, Q50); `spec/borrow-checker.md` §10.2, §10.3.

## Problem

Under the current rules:
- §4.3b: A non-copyable enum payload (`own(T)`) may only be matched with `_`.
- Q36 (§10.2): A field cannot be moved out of a struct.
- Q42 (§10.3): Moving out of `a[i]` or `*p` is error E002.

Consequently, an `own(T)` placed inside an `enum` (such as `Result` or `Option`) can **never** be extracted or even borrowed in safe code. Likewise, safe code cannot implement a `Vec::pop` or `swap` on owned elements without `unsafe`.

## Design Choices

### Choice A: Add borrowing and moving patterns in `match` + a builtin `swap` (Recommended)
1. In `match`, allow:
   - Moving payload bindings when matching an owned value by value (`Shape.Holder(h)` moves `h: own(Chunk)` out and consumes the enum).
   - Borrowing payload bindings when matching a borrow (`match &s { Shape.Holder(h) => ... }` binds `h: ref(_, own(Chunk))`, and `match ^s` binds `h: mut(_, own(Chunk))`).
2. Add a safe prelude/builtin `swap(a: mut(T), b: mut(T)) -> void` (implemented via `unsafe` in the prelude) so owned values can be moved out of structs and arrays by replacing them with another valid value.
- **Pros:** Makes `enum` with `own(T)` actually usable; enables safe containers and state machines without complicating partial-move tracking in structs.
- **Cons:** Adds move/borrow pattern semantics to `match`.

### Choice B: Full Rust-style partial moves out of structs
Track moved-out fields individually in the borrow checker and drop only the remaining initialized fields.
- **Pros:** Maximum ergonomics for destructuring structs.
- **Cons:** Complex drop-flag lowering in C99; unnecessary if `swap` and consuming `match` exist.

## Proposed Resolution

Adopt **Choice A**:
1. Update §4.3b and Q50 so `match` on a value moves non-copyable payloads (consuming the scrutinee), and `match` on `&e` / `^e` binds payloads by `ref` / `mut`.
2. Add `swap(a: mut(T), b: mut(T)) -> void` to §13.1 builtins so structs and arrays holding `own(T)` can exchange owned elements safely without violating Q36/Q42.