# Proposal: Specify Deref Coercion, Reborrowing, and Shallow vs. Deep `const`

Status: **Decided (4a: Choice B, 4b: Choice A)**
Addresses: `spec/language.md` §4.2, §4.7, §4.8, §6.1, §7.2; `spec/borrow-checker.md` §10.4; `spec/examples/cat.sc`.

## Problem

`spec/examples/cat.sc` does not type-check under the current spec for two reasons:
1. **Missing deref/reborrowing rules:**
   - `c` has type `own(Chunk)`. `copy_fd` expects `mut(Chunk)`. `cat.sc` passes `^c`. By §4.2, `^c` has type `mut(_, own(Chunk))`, not `mut(_, Chunk)`.
   - `chunk` has type `mut(Chunk)`. `filled` expects `ref(a, Chunk)`. `cat.sc` passes `&chunk`. By §4.2, `&chunk` has type `ref(_, mut(Chunk))`, not `ref(_, Chunk)`.
   - §4.8 explicitly forbids subtyping and implicit conversions, and §7.2 only defines auto-deref for field access (`p.f`) and indexing (`p[i]`), not for `&`/`^` or function arguments.
2. **`const` binding vs. pointee mutability:**
   - `cat.sc` declares `const c: own(Chunk) = make_chunk();` and then takes `^c` to mutate `c.data`.
   - §4.7 says "`const` marks a value that cannot be written through." If `const` on a binding forbids taking `^c`, `cat.sc` is illegal.

## Design Choices

### For Borrowing Through `own(T)` / `mut(T)`
- **Choice A: Explicit `*` required (`^*c`, `&*chunk`)**
  - **Pros:** Strictly adheres to Design Rule 2 (explicit over implicit) and §4.8 (no implicit coercions); zero magic in `&`/`^`.
  - **Cons:** Ergonomic friction; requires updating `cat.sc` and every pointer-heavy call site.
- **Choice B: Defined deref-borrowing rules for `own(T)` and `mut(T)` (Recommended)**
  Define explicit, non-transitive place rules in §7.2:
  - Borrowing an `own(T)` value with `&p` / `^p` borrows the owned `T` (yielding `ref(_, T)` / `mut(_, T)`), unless `ref(_, own(T))` is explicitly expected.
  - Reborrowing a `mut(a, T)` with `&m` yields `ref(b, T)` (with `b` bounded by `a`, freezing `m` for `b`), and `^m` yields `mut(b, T)` (reborrow).
  - **Pros:** Matches `cat.sc` and intuitive systems programming; still explicit at the call site (`&` vs `^`).
  - **Cons:** Introduces a targeted coercion/reborrow rule that must be documented in §4.8 and §10.4.

### For `const` on Bindings vs. Pointees
- **Choice A: `const` is transitive (deep immutability, Rust-style)**
  `const c: own(Chunk)` cannot be exclusively borrowed (`^c` is an error); `var c: own(Chunk)` is required to mutate the pointee.
  - **Pros:** Matches §4.7 ("cannot be written through"); simple mental model: `const` means nothing reachable through this binding mutates.
  - **Cons:** Requires changing `const c: own(Chunk)` to `var c: own(Chunk)` in `cat.sc`.
- **Choice B: `const` on a binding is shallow (C-style `Chunk * const c`)**
  `const c: own(Chunk)` only prevents reassigning `c`; mutating `*c` is allowed unless the type is `own(const Chunk)`.
  - **Pros:** Matches `cat.sc` as written; distinguishes rebinding from pointee mutation.
  - **Cons:** Confusing for users expecting `const` to mean immutable data; contradicts current §4.7 wording.

## Proposed Resolution

1. Adopt **Choice B** for deref-borrowing/reborrowing and document the exact rules in §4.8, §7.2, and `spec/borrow-checker.md` §10.4.
2. Adopt **Choice A** (deep `const` for `own(T)` bindings) so §4.7 stays true, and update `cat.sc` to `var c: own(Chunk)` — or, if shallow `const` is preferred, rewrite §4.7 to state explicitly that `const` on a binding prevents rebinding while `const` in a type (`own(const T)`) prevents writing through it.