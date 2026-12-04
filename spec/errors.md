# SafeC Error Handling, Multiple Returns, and `setjmp`/`longjmp`

Date: 2026-12-04. Status: **normative draft**, synchronized with `spec/language.md`, `spec/borrow-checker.md`, and `spec/generics.md`.

Related: `spec/language.md` (§1.4, §4.3b, §6.3, §8.7, §8.9, Annex A), `spec/borrow-checker.md` (§10.3), `spec/generics.md` (§1).

---

## 1. Error model: values, not exceptions

SafeC has **no exceptions** and no hidden stack unwinding. Recoverable errors are returned as values using the prelude tagged union `Result(T, E)`:

```
enum Result(T: type, E: type) {
    Ok(T),
    Err(E),
}
```

- **Unrecoverable faults** (out-of-bounds index, division by zero, failed `requires`) remain traps (`spec/language.md` §14.2).
- Because errors are ordinary return values, `own(T)` scope-end drops (`spec/borrow-checker.md` §10.3) run deterministically on every early exit with zero hidden control flow.

---

## 2. Happy-path syntax sugar (`or` and `?`)

One new reserved keyword, `or`, serves both type position and short-circuit fallback expressions (SafeC uses `||` for boolean OR, so `or` has no conflict):

### 2.1 Type sugar: `T or E`
- `T or E` is sugar for `Result(T, E)`.
- `or` is **non-associative** in type position: nesting requires explicit parentheses (`(A or B) or C`).

### 2.2 Propagation: postfix `?`
- `expr?` (where `expr: Result(T, E)` and the enclosing function returns `Result(U, E)`) desugars to:
  ```
  match expr {
      Ok(v) => v,
      Err(e) => { return Err(e); }
  }
  ```
- Also valid on `Option(T)` inside a function returning `Option(U)` (`None => { return None; }`).
- Every early-exit point is explicit in the source; all `own(T)` locals in exited scopes are dropped in reverse declaration order (`borrow-checker.md` §10.3).

### 2.3 Short-circuit fallback: `expr or fallback`
- Works on both `Result(T, E)` and `Option(T)`:
  - `expr or fallback` evaluates `fallback` **only** when `expr` is `Err(_)` or `None`, yielding `T`.
  - `expr or (e) => { ... }` binds the error `e: E` for inline recovery or divergence (`return`, `break`, `continue`).
- Precedence: looser than `?` and binary operators, tighter than assignment `=`.

```
fn load_port(path: str) -> u16 or AppErr {
    const raw = io.read_file(path)?;
    const cfg = json.parse(raw)?;
    const port = cfg[Dyn.from("port")].try_as_i64()?;
    return Ok(port as u16);
}

fn main() -> i32 {
    const port = load_port("cfg.json") or 8080;
    return 0;
}
```

---

## 3. Error objects (`libsafec`)

- Low-level and embedded code uses zero-allocation `enum` error codes directly as `E`.
- For applications that want rich error context, `libsafec` defines:
  - `requirement Error(T: type) { fn message(self: ref(T)) -> str; }`
  - `ErrObj`: an owned/GC-backed error struct carrying a message, error code, source span, and optional `Option(own(ErrObj))` cause chain.

---

## 4. Multiple return values (tuples)

Independent of error handling, functions may return anonymous tuples `(A, B, ...)` with destructuring bindings:

```
fn divmod(a: u64, b: u64) -> (u64, u64) {
    return (a / b, a % b);
}

const (q, r) = divmod(17, 5);
```

- Lowers directly to a C99 `struct` with positional fields `_0`, `_1`, ...
- Ownership and `Copy` rules follow ordinary struct rules (`borrow-checker.md` §10.1–§10.3).

---

## 5. `setjmp` and `longjmp`

- `<setjmp.h>` is accessible only inside `unsafe` via `cinclude(<setjmp.h>)`.
- Calling `longjmp` across a scope containing live `own(T)` locals bypasses their scope-end drops (`borrow-checker.md` §10.3) and leaks those allocations; jumping into an owned scope is undefined behaviour (same restriction as `goto` in `language.md` §8.6).
- Safe code never uses `setjmp`/`longjmp`.