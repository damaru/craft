# Chapter 7. Error Handling

Craft has no exceptions and no hidden stack unwinding. Failures are split cleanly into two categories (`spec/errors.md`):

- **Unrecoverable bugs** (out-of-bounds index, division by zero, failed `requires` contract, assertion failure) **trap** deterministically, terminating the process or stopping at the host boundary in embedded scripts. Code can trap explicitly with the prelude `trap(msg)` (where `msg: str` may be a literal or runtime string) or `unreachable()`.
- **Recoverable errors** are ordinary return values of type `Result(T, E)` (or `Option(T)` when absence needs no error detail).

## 7.1 `Result(T, E)`, `T or E`, `?`, and `or`

`T or E` is non-associative type sugar for `Result(T, E)`. Three expression forms keep error-propagating code as clean as exceptions while keeping every early return visible at the call site (`book/examples/ch-07/parse_port.craft`):

```craft
enum ParseErr {
    Empty,
    BadDigit,
    Overflow,
}

fn parse_u16(s: str) -> u16 or ParseErr {
    if s.len == 0 {
        return Err(ParseErr.Empty);
    }
    var acc: u32 = 0;
    for b in s {
        if b < '0' || b > '9' {
            return Err(ParseErr.BadDigit);
        }
        acc = acc * 10 + ((b - '0') as u32);
        if acc > 65535 {
            return Err(ParseErr.Overflow);
        }
    }
    return Ok(acc as u16);
}

fn load_port(s: str) -> u16 or ParseErr {
    const p = parse_u16(s)?;
    return Ok(p);
}

fn main() -> i32 {
    const port = load_port("8080") or 80;
    const alt = load_port("bad") or else (e) {
        return 1;
    };
    return (port + alt) as i32;
}
```

How the three forms work:

| Form | On `Ok(v)` / `Some(v)` | On `Err(e)` / `None` |
|---|---|---|
| `expr?` | Evaluates to `v` | Converts `e` via `ErrFrom` if needed, runs `defer`/`Drop` on exited scopes, and returns `Err(e)` / `None` from the enclosing function |
| `expr or fallback` | Evaluates to `v` (`fallback` is **not** evaluated) | Evaluates and yields `fallback` |
| `expr or else (e) { ... }` | Evaluates to `v` | Runs the block with `e: E` in scope (`expr or else { ... }` for `Option`) |

Key details:

- **`or else` is a block, not a closure:** `return`, `break`, and `continue` inside `or else (e) { ... }` exit the enclosing function or loop directly, with zero closure overhead.
- **Non-associative `or`:** chaining `a or b or c` without parentheses is error **E106** so precedence is always unambiguous.
- **Explicit `Option`/`Result` conversion:** `Option(T)` and `Result(T, E)` never convert implicitly. Use `res.ok()` (`Result -> Option`) and `opt.ok_or(err)` (`Option -> Result`).

## 7.2 Error Conversion (`ErrFrom`) and Rollback with `defer (e)`

Real functions combine multiple error sources (I/O, parsing, validation). When `?` is applied to `Result(T, F)` inside a function returning `Result(U, E)`, Craft converts `F` to `E` using the prelude requirement `ErrFrom(E, F)` (`book/examples/ch-07/err_from_defer.craft`):

```craft
use io = include(std/io.craft);
use fs = include(std/fs.craft);
use rw = include(std/rw.craft);

enum AppErr {
    Io(rw.IoErr),
    BadFormat,
}

satisfy ErrFrom(AppErr, rw.IoErr) {
    const from_err = (e: rw.IoErr) -> AppErr => AppErr.Io(e);
}

fn copy_and_check(src: str, dst: str) -> usize or AppErr {
    const raw = io.read_file(src)?;
    if raw.len() == 0 {
        return Err(AppErr.BadFormat);
    }
    defer (e) {
        fs.remove_file(dst);
    }
    io.write_file(dst, raw[..])?;
    return Ok(raw.len());
}

fn main() -> i32 {
    const n = copy_and_check("in.txt", "out.txt") or else (e) {
        return 2;
    };
    return n as i32;
}
```

Notice three patterns working together here:

1. **Module homes:** `io.read_file` and `io.write_file` live in `std/io`, `fs.remove_file` lives in `std/fs`, and the shared error type `IoErr` (along with `Reader` and `Writer`) lives in `std/rw`. Because every I/O module shares `rw.IoErr`, `?` composes across `std/io`, `std/fs`, `std/net`, and `std/process` with **zero** conversion boilerplate.
2. **`ErrFrom(AppErr, rw.IoErr)`:** lets both `io.read_file(src)?` and `io.write_file(dst, raw[..])?` convert `rw.IoErr` into `AppErr.Io(e)` automatically.
3. **Error-only cleanup (`defer (e) { ... }`):** unlike plain `defer { ... }`, `defer (e) { ... }` executes **only** when the enclosing block exits via an `Err` return or `?`, borrowing the error as `e: ref(_, E)`. On `Ok(raw.len())`, `fs.remove_file(dst)` is skipped; if `io.write_file` fails, the partial destination file is cleaned up automatically.

## 7.3 Error Objects (`Error` and `ErrObj`)

Flat error enums are ideal for libraries and hot paths (zero allocation, exhaustive `match`). Application code often prefers a single rich error type with messages, source locations, and cause chains:

- **`std/error` (Tier 1, no allocator):** defines the library requirement:
  ```craft
  requirement Error(T: type) {
      fn message(a: lifetime, self: ref(a, T)) -> str(a);
  }
  ```
  Every standard library error type satisfies `Error`. `std/error` also exposes `Errno`, `errno()`, and `set_errno(v)` for C interop.
- **`std/errobj` (Tier 2, allocating):** defines `ErrObj`, an owned error carrying a heap message, an integer code, a source span, and an `Option(own(ErrObj))` cause chain. Construct one with `ErrObj.new(code, msg)` or `errobj.here(code, msg)` (which automatically captures the call site's file and line).
- **Universal `?` conversion:** `std/errobj` provides `satisfy(F: type) ErrFrom(own(ErrObj), F) where Error(F)`. A function returning `T or own(ErrObj)` can therefore use `?` on any library error directly without defining a custom wrapper enum.

## 7.4 Multiple Returns and `setjmp`/`longjmp`

- **Tuples for non-error multi-return:** when a function naturally produces several values (not an error), return a tuple `(A, B)` and destructure it at the call site: `const (q, r) = divmod(a, b);`.
- **`setjmp`/`longjmp` (`std/setjmp`, `unsafe`-only):** for legacy C interop or specialized non-local control flow, import `use sj = include(std/setjmp.craft);` (requires the target capability `c_setjmp`, otherwise **E214**; `cinclude` does not translate `<setjmp.h>`). Strict compiler checks (**E407**) enforce C99 §7.13.1.1 safety:
  - `sj.setjmp(^jb)` may appear only as the whole condition of an `if`, `match`, or `while` (an `unsafe { sj.setjmp(^jb) }` wrapper counts as the call); a `match` on it may use only integer-literal arms plus `default` without binding the value.
  - A function calling `setjmp` may declare **no** owner locals and contain **no** `defer` blocks.
  - `sj.longjmp` has an `unsafe` precondition: it must never leave a `scope` body or concurrent task, and must never unwind past a stack frame holding live owners, lock guards, or `defer` blocks (doing so bypasses their drops and is undefined behaviour).

## 7.5 Exercises

1. Extend `parse_port.craft` with a `fn parse_host_port(s: str) -> (str, u16) or ParseErr` helper (or add a `MissingColon` variant to `ParseErr`) that splits on `':'` and parses the port with `parse_u16(...)?.`
2. In `err_from_defer.craft`, add a second `defer (e)` that logs the error before `fs.remove_file(dst)`. In what order do the two `defer (e)` blocks execute when `io.write_file` fails?
3. Explain why `defer (e)` borrows `e` as `ref(_, E)` instead of moving `e` by value.
4. When should a library function return `Option(T)` vs `Result(T, MyErr)` vs `Result(T, own(ErrObj))`?

---
[← Chapter 6. Structs, Enums, Unions, and Memory](ch06-structures-and-memory.md) | [Index](index.md) | [Next: Chapter 8. Generics, Requirements, and Trait Objects →](ch08-generics-and-traits.md)
