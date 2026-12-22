# std/error: the `Error` requirement and `errno`

Tier: 1 (no allocator)
Depends on: none beyond the prelude (`str`)
Replaces: `<errno.h>` (`errno`, `strerror`), ad-hoc integer error codes with a global

## Purpose and scope

Errors are values (`errors.md` §1). Low-level and embedded code uses plain `enum` codes as `E` in `Result(T, E)`. This module is the shared vocabulary above that:

- `Error`: the requirement every library error type satisfies, giving a human-readable message that borrows from the error value. It is a library requirement, not a prelude one: no language mechanism uses it (`?` uses the prelude `ErrFrom`), and reserving `Error` under would forbid the most common user enum name.
- `errno` access and a typed `Errno` error, replacing `<errno.h>`.

The owned, chained application error `ErrObj` is in `std/errobj` (`errobj.md`, Tier 2): it owns a `String`, and keeping it here made `std/error` import `std/str`, which imports `std/error`. Each module satisfies `Error` for its own error types in its own unit (`rules.md` H.3, place 2), importing only `std/error`; the graph is `error` <- `fmt` <- `str`, `vec`, `utf8` <- `errobj`, with no cycle.

Not in scope: `ErrObj` and the `ErrFrom(own(ErrObj), F)` satisfaction (`std/errobj`); exceptions or unwinding (none, `errors.md` §1); the error types of other modules (each module declares and documents its own: `IoErr` in `std/rw`, `Utf8Err` in `std/utf8`, `NulErr` in `std/str`, `BorrowErr` in `std/cell`, `AllocErr` in `std/mem`); the `?`, `or`, `or else` syntax and the prelude requirement `ErrFrom` (`errors.md` §2, prelude, not redeclared); traps (`language.md` §14.4, not catchable); `setjmp`/`longjmp` (`std/setjmp`).

## Import

```
use error = include(std/error.craft);
```

`error` is also the name of the compile-time function `error("msg")` (`language.md` §3.1, E601, E210), so this alias may collide in a unit that uses it; the examples use `use err = include(std/error.craft);`. After the import: `err.Error`, `err.Errno`, `err.errno`, `err.set_errno`.

## Types

```
pub requirement Error(T: type) {
    fn message(a: lifetime, self: ref(a, T)) -> str(a);
}

pub struct Errno { pub code: c_int }          //
```

- `Error` (anchor): `message` returns text that borrows from the error value, or a literal `str(static)` (`language.md` §4.4). It has no laws. A conforming `message` must not trap, must not allocate, and must return the same bytes for the same value (documentation obligations, not checked `law`s). It has only `message`; no `cause` or `code` operation.
- `Errno`: the value of the thread's `errno`. `Copy`, `Zeroable` (zero means "no error"), `Send`, `Sync`, no drop; lowers to a struct with one `int`.

## Requirements

`Error` (above) is the module's one requirement (`errors.md` §3). Satisfactions, written here because only this unit can write them (the type is a prelude, primitive or generic form with no other home, `rules.md` H.3):

- `Error(Cancelled)`: `message` returns `"cancelled"`. `Cancelled` is a prelude type, so the satisfaction is written in the requirement's unit (place 1).
- `Error(Errno)`: see `message` below.
- a generic satisfaction `satisfy(T: type) Error(own(T)) where Error(T)` so `where Error(E)` accepts `own(ErrObj)` and other boxed errors: `message` forwards to the pointee. It has no head type (peeling `own` reaches a parameter), so it is legal only here (place 1).

Satisfactions of `Error` written by other modules for their error types, each in the type's own unit (`rules.md` H.3, place 2): `Utf8Err` (`std/utf8`), `NulErr` (`std/str`), `BorrowErr` (`std/cell`), `AllocErr` (`std/mem`), `FmtErr` (`std/fmt`), `IoErr` (`std/rw`; also the error of `std/fs`, `std/os`, `std/process`, `std/net` sockets), `NetErr` (`std/net`), `TimeErr`, `SystemTimeErr` (`std/time`), `EncodingErr` (`std/encoding`), `JsonErr` (`std/json`), `DynErr` (`std/dyn`), `ParseErr` (`std/num`), `CliErr`, `ArgParseErr` (`std/cli`), `LogErr` (`std/log`), `EntropyErr` (`std/rand`), `RecvErr`, `TryRecvErr`, `SendErr(T)` (`std/sync`), `ErrObj` (`std/errobj`). The module that declares an error type writes the satisfaction; `std/error` writes none of them (that would invert the dependency).

The conversions into `own(ErrObj)` (the generic `ErrFrom(own(ErrObj), F) where Error(F)`) and the plumbing from library errors to an application error are in `errobj.md` §Requirements. No library module provides any other `ErrFrom` satisfaction.

## Functions and methods

```
pub fn errno() -> c_int;
pub fn set_errno(v: c_int);
pub fn Errno.current() -> Errno;
pub fn Errno.message(a: lifetime, self: ref(a, Errno)) -> str(a);
```

- `errno()`, `set_errno(v)`: safe Craft wrappers, in this module's FFI-facing part (`language.md` §13.4), over the libcraft shim `int sc_errno_get(void)` and `void sc_errno_set(int)` (C `errno` is a macro, so it cannot be named from Craft). They read and write the calling thread's `errno`: thread-local on POSIX and C11 targets, and the one thread under the `single` binding. The value is meaningful only immediately after the foreign call that set it, because any libc or binding call may clobber it. They are for the user's own `extern "C"` calls; a binding's own errors go through `sc_os_raw_error` (`os.md` §9.2). Safe; O(1). `set_errno(0)` before a C call that reports only through `errno`, then `errno()`, is the idiom. Calls into C that may set `errno` are `unsafe` and made by the caller.
- `Errno.current()`: `Errno { code: errno() }`. `Errno.message`: a `str(static)`: `"no error"` for 0 and, for the three codes C99 defines, `"domain error"` (`EDOM`), `"result out of range"` (`ERANGE`), `"illegal byte sequence"` (`EILSEQ`); any other code `"system error"` (no allocation and no thread-unsafe `strerror` call; `ErrObj.from_errno` in `std/errobj` gives the full platform text).

## Errors

- The module returns no `Result`. `Errno` is an error *carrier*; it never fails.
- Contract failures trap: none.
- Diagnostics raised by misuse: **E505** (a type used where `Error(T)` is required has no satisfaction), **E010** (a function returning a `message` `str` not tied to its error), **E507** (an `Error` satisfaction for a type written outside the unit of the requirement or of the type), **E506** (a user `Error(own(MyErr))`, which overlaps the generic satisfaction above).

## Safety

- No `unsafe` in the public API. Internally: the `errno` read/write through a libcraft C99 function (the `errno` macro is not translated, `language.md` §3.3).
- Invariants: the `str(a)` of `message` is tied to the receiver, so it cannot outlive the error or outlast a mutation of it.

## C lowering and platform

- `Error(T)` is a static-dispatch requirement: each `where Error(T)` instantiation binds `message` to the unique satisfaction (`rules.md` H.4). Trait-object use is allowed: `dyn_ref(a, Error)` is object-safe because lifetime parameters are exempt; nothing requires it.
- `Errno` lowers to a struct holding one `int`.
- `errno()` and `set_errno` lower to the libcraft C99 shim `int sc_errno_get(void)` and `void sc_errno_set(int)` wrapping the `errno` macro (the macro is an lvalue expression and may expand to a function call; it must be evaluated in C).
- Freestanding: the whole module is available (no allocator, no `std/str`).

## Examples

```
use err = include(std/error.craft);

enum ParseErr { Empty, TooLong(usize) }

satisfy err.Error(ParseErr) {
    const message = (a: lifetime, self: ref(a, ParseErr)) -> str(a) => match self {
        ParseErr.Empty => { "empty input" }
        ParseErr.TooLong(_) => { "input too long" }
    };
}

fn describe(e: ref(err.Errno)) -> str(static) {
    return e.message();
}
```

The `satisfy ... { const message = (a: lifetime, self: ref(a, ParseErr)) -> str(a) => ...; }` form follows the `ErrFrom` example of `errors.md` §2.3; the match-in-closure body is illustrative. For an owned error with a cause chain see the examples of `errobj.md`.
