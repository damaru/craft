# SafeC Control Flow: `defer`, Extended Patterns, and Labelled Loops

Date: 2026-12-04. Status: **normative draft**, synchronized with `spec/language.md`, `spec/borrow-checker.md`, and `spec/errors.md`.

Related: `spec/language.md` (§8.4, §8.5, §8.8, Annex A), `spec/borrow-checker.md` (§10.2, §10.3, §10.4), `spec/errors.md` (§2).

---

## 1. Block-scoped `defer`

`defer` registers cleanup code to run when the enclosing lexical block exits. No extra `errdefer` keyword is needed; `defer` has two forms:

- **`defer { ... }`**: runs on **every** exit of the enclosing block (normal fall-through, `break`, `continue`, `return`, or `?` early exit).
- **`defer (e) { ... }`**: runs **only** when the enclosing block is exited via `return Err(...)` or `?` (`spec/errors.md`), binding `e: ref(_, E)` (read-only borrow of the error value being returned, so moving `Err(e)` to the caller remains valid). Using `defer (e)` in a function that does not return `Result(T, E)` is a compile-time error.

### Ordering and borrow rules
- **LIFO interleaving:** `defer` blocks and `own(T)` scope-end drops (`borrow-checker.md` §10.3) run in strict reverse declaration order within each exited block. Only `defer` statements already executed along the control-flow path run.
- **No non-local jumps:** `return`, `break`, `continue`, and `?` are forbidden inside a `defer` body.
- **Borrows:** a `defer` block borrows any outer local it references from the `defer` statement until the enclosing block exits (`borrow-checker.md` §10.4).

---

## 2. Extended `match` patterns (H13)

Extends `spec/language.md` §8.4 with four pattern forms:

- **Wildcard:** `_` matches any value without binding.
- **OR-patterns:** `p1 | p2` matches if either pattern matches. Every alternative must bind the exact same set of variable names with identical types.
- **Inclusive integer/byte ranges:** `lo..=hi` (where `lo` and `hi` are closed integer/char constants with `lo <= hi`).
- **Struct and tuple destructuring:** `Point { x, y: 0 }` (omitted fields match with `..` or explicit `_`) and `(a, b)`.
- **Guards:** `pattern if cond => { ... }` where `cond: bool` may reference variables bound by `pattern` (read-only).

### Exhaustiveness and ownership
- Guarded arms do **not** count toward exhaustiveness; an unguarded fallback arm or `default` is still required.
- Destructuring follows `borrow-checker.md` §10.2: `match s` copies `Copy` fields and moves non-`Copy` fields (consuming `s`); `match &s` binds `ref(_, F)`; `match ^s` binds `mut(_, F)`.

---

## 3. Labelled `break` and `continue`

A `while` or `for` loop may carry a label `name:` directly before the loop keyword:

```
outer: while cond {
    for x in items {
        if x == target { break outer; }
        if x == skip { continue outer; }
    }
}
```

- `break name;` exits the labelled loop; `continue name;` jumps to the next iteration of the labelled loop.
- All `own(T)` locals and `defer` blocks in every intermediate scope being exited run in reverse declaration order (`borrow-checker.md` §10.3).
- Loop labels are scoped to their loop body and cannot be targeted by `unsafe` `goto` (§8.6).