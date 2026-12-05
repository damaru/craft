# std/error: the `Error` requirement, the owned `ErrObj`, and `errno`

Date: 2026-12-05
Status: Specified-anchor for `Error` and `ErrObj` (`errors.md` §3); `errno` mapping and the accessors are (new)
Tier: 1 for `Error`; `ErrObj` needs `String` and the allocator, so effectively Tier 2 (L-error-1)
Anchor: `spec/errors.md` §3 (normative), §2.2 (`ErrFrom`, `?`); `spec/language.md` Q126, Q129, §13.4 (`errno`), §11.4, §4.4; `spec/memory.md` §4a
Depends on: `std/str` (`String`; import cycle, L-error-1), `std/meta` (`Location`, Q153)
Replaces: `<errno.h>` (`errno`, `strerror`), ad-hoc integer error codes with a global

## Purpose and scope

Errors are values (`errors.md` §1). Low-level and embedded code uses plain `enum` codes as `E` in `Result(T, E)`. This module is the shared vocabulary above that:

- `Error`: the requirement every library error type satisfies, giving a human-readable message that borrows from the error value.
- `ErrObj`: an owned, heap-allocated error with a code, an owned message, a source span, and an optional chain of causes, for applications that want rich context. `own(ErrObj)` is the usual application error type `E`.
- (new) `errno` access and a typed `Errno` error, replacing `<errno.h>`.

Not in scope: exceptions or unwinding (none, `errors.md` §1); the error types of other modules (each module declares and documents its own: `IoErr` in `std/io`, `Utf8Err` in `std/utf8`, `NulErr` in `std/str`, `BorrowErr` in `std/cell`, `AllocErr` in `std/mem`); the `?`, `or`, `or else` syntax and the prelude requirement `ErrFrom` (`errors.md` §2, prelude, not redeclared); traps (`language.md` §14.4, not catchable); `setjmp`/`longjmp` (`std/setjmp`).

## Import

```
use error = include(std/error.sc);
```

`error` is also the name of the compile-time function `error("msg")` (`language.md` §3.1, E601, E210), so this alias may collide in a unit that uses it (L-error-6); the examples use `use err = include(std/error.sc);`. After the import: `err.Error`, `err.ErrObj`, `err.Errno`, `err.errno`, `err.set_errno`.

## Types

```
pub requirement Error(T: type) {
    fn message(a: lifetime, self: ref(a, T)) -> str(a);
}

pub struct ErrObj {
    code: i64,
    msg: String,                     // owned copy of the message (std/str, memory.md §4a)
    at: Location,                    // source span: std/meta's Location { file, line, col }, filled by new_at or error.here (Q153)
    cause: Option(own(ErrObj)),
}

pub struct Errno { pub code: c_int }          // (new)
```

- `Error` (anchor): `message` returns text that borrows from the error value, or a literal `str(static)` (`language.md` §4.4). It has no laws. A conforming `message` must not trap, must not allocate, and must return the same bytes for the same value (documentation obligations, not checked `law`s).
- `ErrObj` (anchor, Q126): a plain struct, not GC-backed and not GC-carrying (`language.md` §11.4), so it may hold owners. Fields are private (no `pub`), so it is built only through the functions below.
  - Owner: not `Copy`, not `Zeroable`. It needs a drop through `msg`: dropping it drops its fields in reverse order, the cause chain first, then `msg` (`memory.md` §4a; anchor: "drops the message and the cause chain in reverse field order"). Drop of a long chain recurses once per link.
  - `Send` and `Sync` structurally: `i64`, `String`, `Location` (`str(static)` and two `u32`), `Option(own(ErrObj))` are all `Send`/`Sync` (`concurrency.md` §3). Not GC-carrying.
  - It is recursive only through `own(ErrObj)` (a pointer), so its size is fixed.
- `Errno` (new): the value of the thread's `errno`. `Copy`, `Zeroable` (zero means "no error"), `Send`, `Sync`, no drop; lowers to a struct with one `int`.

## Requirements

`Error` (above) is the module's one requirement (`errors.md` §3). Satisfactions:

- `Error(ErrObj)` (anchor): `message` returns `self.msg.as_str()`, a `str(a)` with the receiver's lifetime.
- (new) `Error(Errno)`: see `message` below.
- (new) a generic satisfaction `satisfy(T: type) Error(own(T)) where Error(T)` so `where Error(E)` accepts `own(ErrObj)` and other boxed errors: `message` forwards to the pointee (L-error-4).
- Satisfactions of `Error` written by other modules for their error types, each in the type's own unit (`rules.md` H.3, place 2): `Utf8Err` (`std/utf8`), `NulErr` (`std/str`), `BorrowErr` (`std/cell`), `AllocErr` (`std/mem`), `FmtErr` (`std/fmt`), `IoErr` (`std/io`; also the error of `std/fs`, `std/os`, `std/process`, `std/net` sockets), `NetErr` (`std/net`), `TimeErr`, `SystemTimeErr` (`std/time`), `EncodingErr` (`std/encoding`), `JsonErr` (`std/json`), `CliErr`, `ArgParseErr` (`std/cli`), `LogErr` (`std/log`), `EntropyErr` (`std/rand`), `RecvErr`, `TryRecvErr`, `SendErr(T)` (`std/sync`). The module that declares an error type writes the satisfaction; `std/error` writes none of them (that would invert the dependency).
- **How the library's errors reach an application error (the plumbing, consistency pass).** (1) No library module other than `std/error` provides `ErrFrom` satisfactions: `ErrFrom(E, F)` is legal only in the unit of the target error `E` or of the head of the first argument, which for a library `F` into a user `E` is always the user's unit (`errors.md` §2.3 shows it). (2) For an application whose `E` is `own(ErrObj)`, `std/error` writes `satisfy(F: type) ErrFrom(own(ErrObj), F) where Error(F)` (legal: peeling `own` reaches the head `ErrObj`, L-error-4, Q138), which stores `from_error(&e)` of any `Error` value; the explicit form is `ErrObj.from_error(&e)` (new), which stores the `message` of any `Error` value (loses the structured value; the `code` is 0), and `ErrObj.from_errno` for C errors. (3) The hosted I/O modules share `IoErr` so `?` between them needs no conversion; `NetErr` is converted to `IoErr` with `NetErr.to_io`. (4) `Result(T, F)` with `where Error(F)` generic code needs only `message`.

## Functions and methods

### As anchored (`errors.md` §3, Q126)

```
pub fn ErrObj.new(a: lifetime, code: i64, msg: str(a)) -> own(ErrObj);
pub fn ErrObj.with_cause(self: own(ErrObj), c: own(ErrObj)) -> own(ErrObj);
pub fn ErrObj.message(a: lifetime, self: ref(a, ErrObj)) -> str(a);
```

- `new(code, msg)`: copies `msg` into a `String` (`String.from_str`) and allocates the object with `box` (`language.md` §11.2); allocation failure traps. A plain function cannot see its caller (no `track_caller` in v1, `language.md` §3.5, Q153), so `new` records an empty span (`file` is `""`, `line` and `col` 0); use `new_at`, or the `fn @` front-end `error.here(code, msg)`, which expands to `ErrObj.new_at(code, msg, Location { file: file(), line: line(), col: meta.column() })` at the call site (L-error-2). Two allocations (message, object), O(len(msg)).
- `with_cause(c)`: consumes `self` and `c`, links `c` as the cause, and returns the same object. (new, anchor says only "chains a cause") An existing cause is dropped, not preserved (L-error-3). O(1) apart from the dropped chain.
- `message`: the `Error` operation for `ErrObj`; O(1), no allocation.

### (new) Construction, accessors, errno

```
pub fn ErrObj.new_at(a: lifetime, code: i64, msg: str(a), at: Location) -> own(ErrObj);
pub fn @here(code: expr, msg: expr) -> expr;   // front-end: new_at with the position of the call (Q153)
pub fn ErrObj.from_error(T: type, e: &T) -> own(ErrObj) where Error(T);
pub fn ErrObj.from_errno(code: c_int) -> own(ErrObj);
pub fn ErrObj.code(self: &ErrObj) -> i64;
pub fn ErrObj.file(self: &ErrObj) -> str(static);
pub fn ErrObj.line(self: &ErrObj) -> u32;
pub fn ErrObj.cause(a: lifetime, self: ref(a, ErrObj)) -> Option(ref(a, ErrObj));

pub fn errno() -> c_int;
pub fn set_errno(v: c_int);
pub fn Errno.current() -> Errno;
pub fn Errno.message(a: lifetime, self: ref(a, Errno)) -> str(a);
```

- `new_at`: as `new` with the given `Location` (declared once in `std/meta`, imported here, Q153). `from_error(e)`: a new object with `code` 0, a copy of `e.message()` as `msg`, and an empty span (`file` is `""`, `line` and `col` 0); lets any `Error` value be stored as an `ErrObj` without a satisfaction of `ErrFrom`.
- `from_errno(code)`: `code` as `i64`, and `msg` a copy of the platform's text for that `errno` value (C `strerror`; `"Unknown error N"` forms are platform text). Allocates.
- `code`, `file`, `line`: field reads (`file` and `line` read `at.file` and `at.line`). `cause`: a shared borrow of the next link, `None` at the end. O(1).
- `errno()`, `set_errno(v)`: safe SafeC wrappers, in this module's FFI-facing part (Q161, `language.md` §13.4), over the libsafec shim `int sc_errno_get(void)` and `void sc_errno_set(int)` (C `errno` is a macro, so it cannot be named from SafeC). They read and write the calling thread's `errno`: thread-local on POSIX and C11 targets, and the one thread under the `single` binding. The value is meaningful only immediately after the foreign call that set it, because any libc or binding call may clobber it. They are for the user's own `extern "C"` calls; a binding's own errors go through `sc_os_raw_error` (`os.md` §9.2). Safe; O(1). `set_errno(0)` before a C call that reports only through `errno`, then `errno()`, is the idiom. Calls into C that may set `errno` are `unsafe` and made by the caller.
- `Errno.current()`: `Errno { code: errno() }`. `Errno.message`: a `str(static)`: `"no error"` for 0 and, for the three codes C99 defines, `"domain error"` (`EDOM`), `"result out of range"` (`ERANGE`), `"illegal byte sequence"` (`EILSEQ`); any other code `"system error"` (no allocation and no thread-unsafe `strerror` call; `from_errno` gives the full platform text).

## Errors

- The module returns no `Result`. `ErrObj` and `Errno` are error *carriers*; construction failures are allocation traps (`language.md` §14.4).
- Contract failures trap: none apart from allocation.
- Diagnostics raised by misuse: **E505** (a type used where `Error(T)` is required has no satisfaction; `?` into `own(ErrObj)` without an `ErrFrom` satisfaction), **E002** (use of an `own(ErrObj)` after `with_cause` or a move), **E010** (a function returning a `message` `str` not tied to its error), **E507** (an `Error` satisfaction for a type written outside the unit of the requirement or of the type), **E003** (calling a `self: ^` method through a shared borrow).

## Safety

- No `unsafe` in the public API. Internally: allocation of the object and message (`box`, `String`), and the `errno` read/write through a libsafec C99 function (the `errno` macro is not translated, `language.md` §3.3, Q67).
- Invariants: `msg` is a valid owned `String` for the object's life; `cause` links form a finite chain owned exclusively (no sharing, `own`); `file` is `str(static)`; the `str(a)` of `message` is tied to the receiver, so it cannot outlive the error or outlast a mutation of it.

## C lowering and platform

- `Error(T)` is a static-dispatch requirement: each `where Error(T)` instantiation binds `message` to the unique satisfaction (`rules.md` H.4). Trait-object use is allowed: `dyn_ref(a, Error)` is object-safe because lifetime parameters are exempt (Q154, L-error-3a).
- `ErrObj` lowers to a struct of `int64_t`, the `String` struct, the `Location` struct (a `str` struct and two `uint32_t`), and a nullable pointer for `Option(own(ErrObj))`; allocation by `calloc`/`free` (`language.md` §11.2). `Errno` lowers to a struct holding one `int`.
- `errno()` and `set_errno` lower to the libsafec C99 shim `int sc_errno_get(void)` and `void sc_errno_set(int)` wrapping the `errno` macro (the macro is an lvalue expression and may expand to a function call; it must be evaluated in C). `from_errno` uses `strerror` (C99 `<string.h>`; not thread-safe in C99), or `strerror_r` on targets that have it through the platform layer.
- Freestanding: `Error` and `Errno` are available; `ErrObj` and `from_errno` need an allocator and `std/str`.

## Examples

```
use err = include(std/error.sc);
use text = include(std/str.sc);

enum ParseErr { Empty, TooLong(usize) }

satisfy err.Error(ParseErr) {
    const message = (a: lifetime, self: ref(a, ParseErr)) -> str(a) => match self {
        ParseErr.Empty => { "empty input" }
        ParseErr.TooLong(_) => { "input too long" }
    };
}

fn load(path: str) -> i32 or own(err.ErrObj) {
    const cpath = text.CString.from_str(path) or else (_) {
        return Err(err.ErrObj.new(22, "path contains a NUL byte"));
    };
    return Ok(0);
}

fn chain() -> own(err.ErrObj) {
    const low  = err.ErrObj.from_errno(2);                    // "No such file or directory" (platform text)
    const high = err.ErrObj.new(1, "cannot load config");
    return high.with_cause(low);
}

fn report(e: &err.ErrObj) {
    var cur: Option(&err.ErrObj) = Some(e);                   // follow the chain
    while true {
        match cur {
            Some(x) => { /* x.message() */ cur = x.cause(); }
            None => { break; }
        }
    }
}
```

The `satisfy ... { const message = (a: lifetime, self: ref(a, ParseErr)) -> str(a) => ...; }` form follows the `ErrFrom` example of `errors.md` §2.3; the match-in-closure body is illustrative.

## Open questions

- **L-error-1** Import cycle and tier. `ErrObj` owns a `String` (`errors.md` §3), so `std/error` imports `std/str`; `std/str` satisfies `Error(NulErr)` and so imports `std/error`; `std/utf8` and `std/cell` also import it. A cycle is E202 (`language.md` §2.1), and `std/error` is catalogued Tier 1 although `ErrObj` needs the allocator. Options: (a) move `Error` (and `ErrFrom`) into the prelude and keep `ErrObj` in `std/error` (Tier 2); (b) split `ErrObj` into a second unit; (c) write all `Error` satisfactions of other modules inside `std/error`, which then imports `std/str`, `std/utf8`, `std/cell`. Recommend (a).
- **L-error-2** `ErrObj.new` records "source span, from `file()` and `line()`" (`errors.md` §3). **Resolved (Q153):** a plain function cannot see its caller, so `ErrObj.new_at(code, msg, at: Location)` takes the span explicitly and the `fn @` front-end `error.here(code, msg)` fills it from `file()`, `line()` and `meta.column()` at the call site; `Location` is declared once in `std/meta`; `line()` is `u32`; `errors.md` §3 is updated.
- **L-error-3** `with_cause` on an object that already has a cause: (a) replace and drop the old cause (this file); (b) append at the end of the chain (O(depth), lossless). The anchor says only "chains a cause". Recommend (b).
- **L-error-3a** **Resolved (Q154):** `generics.md` §5 exempts lifetime parameters (and `where` clauses relating only lifetimes) from the object-safety rule, so `dyn_ref(a, Error)` is accepted.
- **L-error-4** Conversions into `own(ErrObj)`: `?` needs `ErrFrom(own(ErrObj), F)`. **Resolved (Q138):** the head type is found by peeling `own`, so `satisfy(F: type) ErrFrom(own(ErrObj), F) where Error(F)` has head `ErrObj` and is legal in `std/error` (place 2); a user `ErrFrom(own(ErrObj), X)` is E507 in a user unit (neither `ErrFrom`'s nor `ErrObj`'s). `satisfy(T: type) Error(own(T)) where Error(T)` has no head (peeling `own` reaches a parameter) and is legal in `std/error` because it declares `Error` (place 1). A user `Error(own(MyErr))` would overlap it (E506).
- **L-error-5** **Resolved (Q161):** `errno()`/`set_errno` live in `std/error` as safe wrappers over the libsafec shim `sc_errno_get`/`sc_errno_set` (`language.md` §13.4); `Errno` is the typed form.
- **L-error-6** Alias `error` collides with the compile-time function `error(...)` (E210 / Q128 namespace). Options: always use another alias (`err`), or rename the compile-time function. Recommend documenting the `err` alias.
