# std/error: the `Error` requirement and `errno`

Date: 2026-12-05
Status: Specified-anchor for `Error` (`errors.md` §3); `errno` mapping and the accessors are (new)
Tier: 1 (no allocator; `ErrObj` moved to `std/errobj`, Tier 2, Q169)
Anchor: `spec/errors.md` §3 (normative), §2.2 (`ErrFrom`, `?`); `spec/language.md` Q126, Q142, Q169, §13.4 (`errno`), §4.4
Depends on: none beyond the prelude (`str`)
Replaces: `<errno.h>` (`errno`, `strerror`), ad-hoc integer error codes with a global

## Purpose and scope

Errors are values (`errors.md` §1). Low-level and embedded code uses plain `enum` codes as `E` in `Result(T, E)`. This module is the shared vocabulary above that:

- `Error`: the requirement every library error type satisfies, giving a human-readable message that borrows from the error value. It is a library requirement, not a prelude one: no language mechanism uses it (`?` uses the prelude `ErrFrom`, Q126), and reserving `Error` under Q86 would forbid the most common user enum name (Q169).
- (new) `errno` access and a typed `Errno` error, replacing `<errno.h>`.

The owned, chained application error `ErrObj` is in `std/errobj` (`errobj.md`, Tier 2): it owns a `String`, and keeping it here made `std/error` import `std/str`, which imports `std/error` (L-error-1, Q169). Each module satisfies `Error` for its own error types in its own unit (`rules.md` H.3, place 2), importing only `std/error`; the graph is `error` <- `fmt` <- `str`, `vec`, `utf8` <- `errobj`, with no cycle.

Not in scope: `ErrObj` and the `ErrFrom(own(ErrObj), F)` satisfaction (`std/errobj`); exceptions or unwinding (none, `errors.md` §1); the error types of other modules (each module declares and documents its own: `IoErr` in `std/rw`, `Utf8Err` in `std/utf8`, `NulErr` in `std/str`, `BorrowErr` in `std/cell`, `AllocErr` in `std/mem`); the `?`, `or`, `or else` syntax and the prelude requirement `ErrFrom` (`errors.md` §2, prelude, not redeclared); traps (`language.md` §14.4, not catchable); `setjmp`/`longjmp` (`std/setjmp`).

## Import

```
use error = include(std/error.sc);
```

`error` is also the name of the compile-time function `error("msg")` (`language.md` §3.1, E601, E210), so this alias may collide in a unit that uses it (L-error-6); the examples use `use err = include(std/error.sc);`. After the import: `err.Error`, `err.Errno`, `err.errno`, `err.set_errno`.

## Types

```
pub requirement Error(T: type) {
    fn message(a: lifetime, self: ref(a, T)) -> str(a);
}

pub struct Errno { pub code: c_int }          // (new)
```

- `Error` (anchor): `message` returns text that borrows from the error value, or a literal `str(static)` (`language.md` §4.4). It has no laws. A conforming `message` must not trap, must not allocate, and must return the same bytes for the same value (documentation obligations, not checked `law`s). It has only `message`; no `cause` or `code` operation.
- `Errno` (new): the value of the thread's `errno`. `Copy`, `Zeroable` (zero means "no error"), `Send`, `Sync`, no drop; lowers to a struct with one `int`.

## Requirements

`Error` (above) is the module's one requirement (`errors.md` §3). Satisfactions, written here because only this unit can write them (the type is a prelude, primitive or generic form with no other home, `rules.md` H.3):

- `Error(Cancelled)` (Q142): `message` returns `"cancelled"`. `Cancelled` is a prelude type, so the satisfaction is written in the requirement's unit (place 1).
- (new) `Error(Errno)`: see `message` below.
- (new) a generic satisfaction `satisfy(T: type) Error(own(T)) where Error(T)` so `where Error(E)` accepts `own(ErrObj)` and other boxed errors: `message` forwards to the pointee (L-error-4). It has no head type (peeling `own` reaches a parameter), so it is legal only here (place 1).

Satisfactions of `Error` written by other modules for their error types, each in the type's own unit (`rules.md` H.3, place 2): `Utf8Err` (`std/utf8`), `NulErr` (`std/str`), `BorrowErr` (`std/cell`), `AllocErr` (`std/mem`), `FmtErr` (`std/fmt`), `IoErr` (`std/rw`; also the error of `std/fs`, `std/os`, `std/process`, `std/net` sockets), `NetErr` (`std/net`), `TimeErr`, `SystemTimeErr` (`std/time`), `EncodingErr` (`std/encoding`), `JsonErr` (`std/json`), `DynErr` (`std/dyn`, Q177), `ParseErr` (`std/num`, Q179), `CliErr`, `ArgParseErr` (`std/cli`), `LogErr` (`std/log`), `EntropyErr` (`std/rand`), `RecvErr`, `TryRecvErr`, `SendErr(T)` (`std/sync`), `ErrObj` (`std/errobj`). The module that declares an error type writes the satisfaction; `std/error` writes none of them (that would invert the dependency).

The conversions into `own(ErrObj)` (the generic `ErrFrom(own(ErrObj), F) where Error(F)`) and the plumbing from library errors to an application error are in `errobj.md` §Requirements. No library module provides any other `ErrFrom` satisfaction.

## Functions and methods

```
pub fn errno() -> c_int;
pub fn set_errno(v: c_int);
pub fn Errno.current() -> Errno;
pub fn Errno.message(a: lifetime, self: ref(a, Errno)) -> str(a);
```

- `errno()`, `set_errno(v)`: safe SafeC wrappers, in this module's FFI-facing part (Q161, `language.md` §13.4), over the libsafec shim `int sc_errno_get(void)` and `void sc_errno_set(int)` (C `errno` is a macro, so it cannot be named from SafeC). They read and write the calling thread's `errno`: thread-local on POSIX and C11 targets, and the one thread under the `single` binding. The value is meaningful only immediately after the foreign call that set it, because any libc or binding call may clobber it. They are for the user's own `extern "C"` calls; a binding's own errors go through `sc_os_raw_error` (`os.md` §9.2). Safe; O(1). `set_errno(0)` before a C call that reports only through `errno`, then `errno()`, is the idiom. Calls into C that may set `errno` are `unsafe` and made by the caller.
- `Errno.current()`: `Errno { code: errno() }`. `Errno.message`: a `str(static)`: `"no error"` for 0 and, for the three codes C99 defines, `"domain error"` (`EDOM`), `"result out of range"` (`ERANGE`), `"illegal byte sequence"` (`EILSEQ`); any other code `"system error"` (no allocation and no thread-unsafe `strerror` call; `ErrObj.from_errno` in `std/errobj` gives the full platform text).

## Errors

- The module returns no `Result`. `Errno` is an error *carrier*; it never fails.
- Contract failures trap: none.
- Diagnostics raised by misuse: **E505** (a type used where `Error(T)` is required has no satisfaction), **E010** (a function returning a `message` `str` not tied to its error), **E507** (an `Error` satisfaction for a type written outside the unit of the requirement or of the type), **E506** (a user `Error(own(MyErr))`, which overlaps the generic satisfaction above).

## Safety

- No `unsafe` in the public API. Internally: the `errno` read/write through a libsafec C99 function (the `errno` macro is not translated, `language.md` §3.3, Q67).
- Invariants: the `str(a)` of `message` is tied to the receiver, so it cannot outlive the error or outlast a mutation of it.

## C lowering and platform

- `Error(T)` is a static-dispatch requirement: each `where Error(T)` instantiation binds `message` to the unique satisfaction (`rules.md` H.4). Trait-object use is allowed: `dyn_ref(a, Error)` is object-safe because lifetime parameters are exempt (Q154, L-error-3a); nothing requires it.
- `Errno` lowers to a struct holding one `int`.
- `errno()` and `set_errno` lower to the libsafec C99 shim `int sc_errno_get(void)` and `void sc_errno_set(int)` wrapping the `errno` macro (the macro is an lvalue expression and may expand to a function call; it must be evaluated in C).
- Freestanding: the whole module is available (no allocator, no `std/str`).

## Examples

```
use err = include(std/error.sc);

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

## Open questions

- **L-error-1** Import cycle and tier. **Resolved (Q169):** `Error` stays here (Tier 1, no imports beyond the prelude) and `ErrObj` moves to the Tier 2 unit `std/errobj`; each module satisfies `Error` for its own types by head type importing only `std/error`, so the graph `error` <- `fmt` <- `str`, `vec`, `utf8` <- `errobj` is acyclic. `Error` is not moved to the prelude: no language mechanism uses it, and reserving it under Q86 would forbid a common user enum name.
- **L-error-2** `ErrObj.new` span. Moved to `errobj.md` (L-errobj-1, resolved Q153, Q169).
- **L-error-3** `with_cause` on an object that already has a cause. Moved to `errobj.md` (L-errobj-2).
- **L-error-3a** **Resolved (Q154):** `generics.md` §5 exempts lifetime parameters (and `where` clauses relating only lifetimes) from the object-safety rule, so `dyn_ref(a, Error)` is accepted.
- **L-error-4** `Error(own(T))`. **Resolved (Q138):** `satisfy(T: type) Error(own(T)) where Error(T)` has no head (peeling `own` reaches a parameter) and is legal in `std/error` because it declares `Error` (place 1). A user `Error(own(MyErr))` would overlap it (E506). The `ErrFrom(own(ErrObj), F)` half moved with `ErrObj` (`errobj.md`, L-errobj-3).
- **L-error-5** **Resolved (Q161):** `errno()`/`set_errno` live in `std/error` as safe wrappers over the libsafec shim `sc_errno_get`/`sc_errno_set` (`language.md` §13.4); `Errno` is the typed form.
- **L-error-6** **Resolved (group C):** document the `err` alias for `std/error`. Alias `error` collides with the compile-time function `error(...)` (E210 / Q128 namespace). Options: always use another alias (`err`), or rename the compile-time function. Recommend documenting the `err` alias.
