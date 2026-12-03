# Proposal: Resolve `gc(T)` Copyability vs. Static `mut` Aliasing

Status: **Decided (Choice A)**
Addresses: `spec/language.md` §4.2, §4.3b, §9.8, §11.4; `spec/borrow-checker.md` §10.4.

## Problem

Two rules in `spec/language.md` conflict:
1. §9.8 states that `gc(T)` is not `Copy`. If a `gc(T)` handle cannot be copied, a GC object can only ever have one owner, making shared/cyclic graphs impossible and reducing `gc(T)` to a leaked `own(T)`.
2. §11.4 states that the static aliasing rules of §10.4 apply to `gc(T)` values. If `gc(T)` handles *are* copyable/shareable, two variables can point to the same GC object simultaneously, so static borrow checking cannot prevent creating two overlapping `mut` borrows (or a `mut` and `ref` borrow) to the same object.

## Design Choices

### Choice A: `gc(T)` is `Copy`, but only yields shared (`ref`) borrows in safe code; mutation requires interior mutability (Recommended)
`gc(T)` is copyable (just a traced pointer). Dereferencing or borrowing a `gc(T)` in safe code produces only `ref(T)`. Exclusive mutation (`mut(T)`) requires either `unsafe` or a library cell type (`GcCell(T)`) that performs a runtime borrow check (like Rust's `Rc<RefCell<T>>`).
- **Pros:** Sound; supports shared and cyclic graphs (the actual purpose of GC); keeps static borrow checker simple and sound.
- **Cons:** Mutating through `gc(T)` is slightly more verbose (requires a cell wrapper or `unsafe`).

### Choice B: `gc(T)` is `Copy`, and every `^g` exclusive borrow on `gc(T)` inserts a runtime borrow check
Every `gc(T)` allocation carries a hidden borrow-state word (reader count / writer flag) checked at runtime on `&g` and `^g`.
- **Pros:** Uniform syntax (`&g`, `^g`) with `own(T)`; sound at runtime.
- **Cons:** Hidden per-object metadata overhead; hidden runtime panics/traps on borrow conflict; complicates C99/Boehm-GC layout and FFI interoperability.

### Choice C: Mark `gc(T)` as **TBD**
Mark garbage-collected pointers as **TBD** alongside reference counting (Annex B, F5).
- **Pros:** Eliminates Boehm GC's non-conforming C99 dependency and removes the entire aliasing conflict.
- **Cons:** Drops one of the three allocation mechanisms in REQ-12 / §11.1.

## Proposed Resolution

Adopt **Choice A** (or **Choice C** if strictly conforming C99 takes precedence):
1. In §9.8 and §4.3b, make `gc(T)` `Copy` (copying the handle copies the pointer).
2. In §11.4, specify that `gc(T)` only permits shared borrows (`&g` -> `ref(T)`) in safe code; forming `^g` directly on `gc(T)` is a compile error, and checked mutation is provided via a library cell type in `libsafec`.