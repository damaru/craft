# Proposal: Control Flow and Ergonomics

Status: **Open (needs a decision)**
Affects: `spec/language.md` §8.4, §8.5, §8.8, Annex B.

## Problem

Four ergonomic control-flow features are currently **TBD**:
1. **`defer` / `errdefer`:** deterministic cleanup for C resources (file descriptors, mutexes) without wrapping every handle in a custom `own(T)` struct.
2. **Error propagation (`?` / `try`):** matching on `Result` at every call site is verbose.
3. **Pattern matching extensions (H13):** guards (`if`), OR-patterns (`1 | 2`), range patterns (`0..=9`), and struct/tuple destructuring.
4. **Labelled `break` / `continue`:** breaking out of nested loops without `unsafe { goto }`.

## Options

### A. Adopt all four with strict, C-friendly semantics
- **`defer { ... }`:** runs at scope exit (including `return`, `break`, `continue`) in LIFO order, interleaved with `own(T)` drops in reverse declaration order. No `defer` inside `defer`; `return`/`break`/`continue` inside `defer` is an error.
- **Error propagation (`?`):** postfix `expr?` on a 2-variant `Result(T, E)` enum (or any type satisfying a prelude `Try` requirement) unwraps `Ok(v)` or returns `Err(e)` early.
- **Patterns:** add OR-patterns (`a | b`), inclusive integer ranges (`0..=9`), and `if guard` (guards do not count toward exhaustiveness).
- **Labelled loops:** `outer: while cond { break outer; }` (reuses `ident:` syntax without conflicting with `goto` labels).
- Pros: eliminates the main reasons users reach for `unsafe { goto }` or boilerplate `match`; lowers trivially to C99.
- Cons: `defer` interacts with `borrow-checker.md` §10.3 (a `defer` block borrows any local it references until scope exit).

### B. Minimal subset (`defer` + labelled `break`/`continue` only)
- Pros: no `Try` requirement or pattern-exhaustiveness complexity.
- Cons: error-heavy code remains verbose.

## Recommendation

**Option A.** `defer`, labelled `break`/`continue`, and OR/range patterns are low-cost and high-value; postfix `?` should be backed by a prelude `Result` type (or `Try` requirement) so it stays explicit.