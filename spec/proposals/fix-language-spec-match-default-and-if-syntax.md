# Proposal: Fix `match` `default`, `if` Statement/Expression Split, and `switch` Keyword

Status: **Decided (10a: Choice A, 10b: Approved, 10c: Choice A)**
Addresses: `spec/language.md` §1.4, §4.3b, §7.7, §8.3, §8.4, Annex A (Q12, Q50), Annex C.

## Problem

1. **Mandatory `default` on exhaustive `match` (§4.3b, §8.4):**
   Requiring a `default` arm *even when every variant of an enum or `bool` is listed* while also enforcing exhaustiveness (FR-14.5) forces unreachable dead code into every exhaustive `match`. In a value-returning function, the programmer must write a dummy return or trap in an arm the compiler already proved unreachable.
2. **`if` statement vs. `if` expression mismatch (§7.7, §8.3, Annex C):**
   §7.7 says "`else` is required" on `if`. §8.3 shows `if cond { ... } else { ... }` without stating `else` is optional. Yet `cat.sc` and Annex C (`if_stmt`) use `if` without `else`.
3. **`switch` non-keyword contradiction (§1.4):**
   §1.4 says "`switch`, `case`, and `do` are not keywords. Using `switch` is an error that names `match`." If `switch` is not a keyword, `switch(x)` must parse as a function call, not an error. If it is always rejected, it is a reserved word.

## Design Choices

### For `match` `default`
- **Choice A: `default` is forbidden or optional on exhaustive `match`; required only on non-exhaustive `match` (integers, partial enum matches) (Recommended)**
  - **Pros:** Eliminates unreachable dead arms; matches Rust/Swift/ML; preserves exhaustiveness safety when new enum variants are added.
  - **Cons:** Reverses Q12's blanket rule.
- **Choice B: Keep `default` mandatory everywhere**
  - **Pros:** Uniform rule.
  - **Cons:** Forces dead code in every `bool` and exhaustive `enum` match; breaks value-returning `match` ergonomics.

### For `switch`
- **Choice A: Make `switch` a reserved word (or contextual diagnostic only when followed by `(...) {`) (Recommended)**
  - **Pros:** Eliminates the contradiction in §1.4.
  - **Cons:** Minor update to §1.4 keyword list.

## Proposed Resolution

1. In §4.3b and §8.4, require `default` only when the patterns do not exhaust the scrutinee's type (e.g., integer matches). For exhaustive `enum` and `bool` matches, omit `default` (and emit a warning if a redundant `default` is written).
2. Separate §7.7 (`if` expression: `else` required, both branches yield the same type) from §8.3 (`if` statement: `else` optional, branches have statement blocks).
3. In §1.4, either add `switch` to the reserved words list with a dedicated diagnostic pointing to `match`, or remove the special-case error.