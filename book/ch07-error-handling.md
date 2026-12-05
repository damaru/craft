# Chapter 7. Error Handling

SafeC has no exceptions and no hidden stack unwinding. Unrecoverable bugs (out-of-bounds index, division by zero, failed `requires`) trap; code can also trap on purpose with the prelude `trap(msg)`, whose `msg` is a `str` of any lifetime (a literal or text built at run time), or `unreachable()`. Recoverable failures are ordinary values of type `Result(T, E)` or `Option(T)` (`spec/errors.md`).

## 7.1 `Result(T, E)`, `T or E`, `?`, and `or`

`T or E` is non-associative type sugar for `Result(T, E)`. Three expression forms keep the happy path concise while leaving every early exit explicit (`book/examples/ch-07/parse_port.sc`):

```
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

- **Postfix `?`:** unwraps `Ok(v)` (or `Some(v)`), or returns `Err(e)` (or `None`) from the enclosing function, running all `own(T)` drops and `defer` blocks along the exited scopes.
- **`expr or fallback`:** short-circuits — evaluates `fallback` only when `expr` is `Err` or `None`.
- **`expr or else (e) { ... }`:** a **block** (not a closure) binding `e: E` (`expr or else { ... }` on `Option`). Because it is a block, `return`, `break`, and `continue` leave the enclosing function or loop directly.

## 7.2 Error Conversion (`ErrFrom`) and `defer (e)`

When `?` is applied to `Result(T, F)` inside a function returning `Result(U, E)`, SafeC converts `F` to `E` through the prelude requirement `ErrFrom(E, F)` (`book/examples/ch-07/err_from_defer.sc`):

```
use io = include(std/io.sc);
use fs = include(std/fs.sc);
use rw = include(std/rw.sc);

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

`io.read_file` and `io.write_file` come from `std/io`, but their error type `IoErr` (like `Reader` and `Writer`) is declared in `std/rw`, which is why the example includes both; `remove_file` is a `std/fs` function. `defer (e) { ... }` executes **only** when the enclosing block exits via an `Err` return or `?`, lending `e: ref(_, E)`. On `Ok(raw.len())`, the rollback block is skipped. `Option` and `Result` never convert implicitly; use `.ok()` and `.ok_or(err)`.

## 7.3 Error Objects, Tuples, and `setjmp`/`longjmp`

- **Rich errors:** `std/error` declares `requirement Error(T: type) { fn message(a: lifetime, self: ref(a, T)) -> str(a); }`, which every library error type satisfies (it is a library requirement, not a prelude one). The owned `ErrObj` lives in its own module, `std/errobj`: a heap message, a code, a source span and an `Option(own(ErrObj))` cause chain, built with `ErrObj.new(code, msg)` or `errobj.here(code, msg)` (which also records the call site). `?` converts any library error `F` with `Error(F)` into `own(ErrObj)`, so application code that wants context rather than flat enums can use `own(ErrObj)` as its `E`. All I/O modules share the one error type `rw.IoErr`, so `?` composes across them with no conversion.
- **Multiple returns:** independent of errors, functions may return tuples `(A, B)` with destructuring `const (q, r) = divmod(a, b);`.
- **`setjmp`/`longjmp`:** allowed only inside `unsafe`, through the compiler-provided `use sj = include(std/setjmp.sc);` (`spec/errors.md` §5; `cinclude` does not translate `setjmp`, Q131, Q157). `setjmp` is a compiler intrinsic that may appear only as the whole condition of an `if`, `match` or `while` (an `unsafe { sj.setjmp(^jb) }` block counts as the call); a `match` on it has only integer-literal arms and a required `default`, and a function that calls it declares no owner locals and has no `defer` (E407). `longjmp` has an `unsafe` precondition (Q186): it must not leave a `scope` body or a task, and must not cross a frame with live owners, guards or `defer`s, because their drops would be bypassed; a violation is undefined behaviour, as is jumping into an owned scope.