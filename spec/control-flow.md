# SafeC Control Flow: `defer`, Extended Patterns, and Labelled Loops

Date: 2026-12-04. Status: **normative draft**, synchronized with `spec/language.md`, `spec/borrow-checker.md`, and `spec/errors.md`.

Related: `spec/language.md` (§8.4, §8.5, §8.8, Annex A), `spec/borrow-checker.md` (§10.2, §10.3, §10.4), `spec/errors.md` (§2).

---

## 1. Block-scoped `defer`

`defer` registers cleanup code to run when the enclosing lexical block exits. No extra `errdefer` keyword is needed; `defer` has two forms:

- **`defer { ... }`**: runs on **every** exit of the enclosing block (normal fall-through, `break`, `continue`, `return`, or `?` early exit).
- **`defer (e) { ... }`**: runs **only** when the enclosing block is exited by a `return` (including the one a `?` performs, `spec/errors.md`) whose returned value is an `Err` at run time, whatever expression produced it (`return Err(x);`, `return r;` with `r` holding an `Err`, or `?`). The test is a check of the returned value's tag on each `return` edge, not a syntactic match (Q126). It does not run on fall-through, `break`, `continue`, or a `return` of `Ok`. It binds `e: ref(_, E)` (read-only borrow of the error value being returned, so moving `Err(e)` to the caller remains valid). Using `defer (e)` in a function that does not return `Result(T, E)` is a compile-time error.

### Ordering and borrow rules
- **LIFO interleaving:** `defer` blocks and owner scope-end drops (`own(T)` and `Drop` types, `borrow-checker.md` §10.3) run in strict reverse declaration order within each exited block. Only `defer` statements already executed along the control-flow path run.
- **Unique active stack (Q86):** because a `goto` may not jump forward over a `defer` statement to a label later in the same or an enclosing block (`spec/language.md` §8.6, E403), whether a `defer` statement has executed is statically determined at every CFG point. The active `defer` stack is therefore unique: conditional path-splitting of exit edges does not exist, and no run-time execution flag is used.
- **No non-local jumps:** `return`, `break`, `continue`, and `?` are forbidden inside a `defer` body.
- **Checking at exit edges (Q79):** a `defer` body is type-checked and name-resolved once, at the `defer` statement, against the names in scope there. Its ownership and borrow effects are checked as if the body were inlined on each exit edge of the enclosing block that leaves through it (fall-through, `break`, `continue`, `return`, `?`), at its LIFO position among the other `defer` bodies and owner drops of that block (`borrow-checker.md` §10.3, §10.12):
  - The `defer` statement itself creates no loan, moves nothing and reads nothing. The places the body uses stay usable, and freely mutable, in the rest of the block.
  - Every loan the body forms starts and ends at the exit edge where the body runs. It conflicts only with loans live at that point (**E001**).
  - Every place the body uses must be usable (not `Moved` or `Freed`) on every exit edge on which the body runs; otherwise the `defer` is error **E002**, naming the exit edge and the move or release.
  - An owner the body moves or releases (for example `drop(x)`, `free(p)` or a call taking `own(T)`) is `Moved`/`Freed` from that point of the exit sequence, so the automatic scope-end drop of that local does not run. Exit edges on which the `defer` statement was not executed run neither the body nor its effects.
  - `defer (e)` is checked the same way on every `return` edge of the block (each may return an `Err`); the body runs under the run-time tag test, and `e: ref(_, E)` borrows the error value being returned for the duration of the body.
- **C99 lowering (implementation quality):** because each exit runs a suffix of its block's LIFO `defer` stack, the C99 lowering may share a block's cleanup sequence with C labels and `goto`: an exit whose active `defer` depth is `k` jumps to the ladder entry that runs `D_k`, ..., `D_1` in exact LIFO order, interleaved with that block's owner drops. Ladder sharing changes no semantics: it preserves exact LIFO order, introduces zero run-time flags, and keeps the run-time `Err` tag test of the returned value for `defer (e)`. Code size is `O(exits + defers)` instead of `O(exits * defers)`. When one inner `defer` set is reached by multiple targets (for example a `break` of a loop and a `return` of the function), the lowering may emit two ladders or inline the small inner `defer` once per target.

---

## 2. Extended `match` patterns (H13)

Extends `spec/language.md` §8.4 with these pattern forms:

- **Wildcard:** `_` matches any value without binding. It may appear at any depth (inside tuple, struct and variant patterns and in OR-patterns). A top-level unguarded `_` arm is a catch-all with the same meaning as `default`; `default` itself is an arm, not a pattern, and may appear only as the whole pattern of the last arm (language.md §8.4, Q121).
- **OR-patterns:** `p1 | p2` matches if either pattern matches. Every alternative must bind the exact same set of variable names with identical types.
- **Inclusive integer/byte ranges:** `lo..=hi` (where `lo` and `hi` are closed integer/char constants with `lo <= hi`).
- **Struct and tuple destructuring:** `Point { x, y: 0 }` (omitted fields match with `..` or explicit `_`) and `(a, b)`. Outside the unit that declares the struct, a struct pattern may name only `pub` fields; naming a private field is E204, and `..` skips private fields (language.md §6.6).
- **Guards:** `pattern if cond => { ... }` where `cond: bool` may reference variables bound by `pattern` (read-only).

### Exhaustiveness and ownership
- Guarded arms do **not** count toward exhaustiveness and never act as the catch-all; an unguarded `default` or top-level `_` arm is still required when the other arms do not exhaust the type (Q121).
- Destructuring follows `borrow-checker.md` §10.2: `match s` copies `Copy` fields and moves non-`Copy` fields (consuming `s`); `match &s` binds `ref(_, F)`; `match ^s` binds `mut(_, F)`. Owner fields not bound by value (`_`, `..`) are dropped at arm entry in reverse field order, and a guard sees by-value bindings only as shared borrows; moves happen after the guard succeeds (Q124).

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
- All owner locals (`own(T)` and `Drop` types) and `defer` blocks in every intermediate scope being exited run in reverse declaration order (`borrow-checker.md` §10.3).
- Loop labels are scoped to their loop body and cannot be targeted by `unsafe` `goto` (§8.6).