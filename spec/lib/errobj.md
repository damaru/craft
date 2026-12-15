# std/errobj: the owned `ErrObj` error object

Date: 2026-12-05
Status: Specified-anchor for `ErrObj` (`errors.md` §3); constructors and accessors beyond the anchor are (new)
Tier: 2 (needs `String` and the allocator; split from `std/error`, Q169)
Anchor: `spec/errors.md` §3 (normative), §2.2 (`ErrFrom`, `?`); `spec/language.md` Q126, Q129, Q138, Q153, Q169; `spec/memory.md` §4a
Depends on: `std/error` (`Error`), `std/str` (`String`), `std/meta` (`Location`, Q153)
Replaces: ad-hoc heap-allocated error records with an owned message and a cause pointer

## Purpose and scope

Errors are values (`errors.md` §1). Low-level code uses plain `enum` codes as `E` in `Result(T, E)`; `std/error` is the shared vocabulary (`Error`, `Errno`). This module is the application-level layer above it:

- `ErrObj`: an owned, heap-allocated error with a code, an owned message, a source span, and an optional chain of causes. `own(ErrObj)` is the usual application error type `E`.
- `ErrFrom(own(ErrObj), F)` for any `F` that satisfies `Error`, so `?` converts any library error into `own(ErrObj)`.
- `errobj.here`, the call-site front-end that fills the span.

`ErrObj` is not in `std/error` because it owns a `String`: putting it there made `std/error` import `std/str`, which imports `std/error` (an E202 cycle, `language.md` §2.1) and made a Tier 1 module need the allocator. With the split the import graph is acyclic: `error` <- `fmt` <- `str`, `vec`, `utf8` <- `errobj`. Each module satisfies `Error` for its own error types in its own unit (`rules.md` H.3, place 2), importing only `std/error`.

Not in scope: the `Error` requirement and `Errno`/`errno` (`std/error`); exceptions or unwinding (none, `errors.md` §1); the error types of other modules; the `?`, `or`, `or else` syntax and the prelude requirement `ErrFrom` (`errors.md` §2, prelude, not redeclared); traps (`language.md` §14.4, not catchable).

## Import

```
use errobj = include(std/errobj.sc);
```

After the import: `errobj.ErrObj`, `errobj.here`. The alias `errobj` does not collide with the compile-time function `error(...)` (`language.md` §3.1, E210), unlike `error` for `std/error` (`error.md` L-error-6). `include(std/errobj.sc);` brings `ErrObj` and `here` in unqualified.

## Types

```
pub struct ErrObj {
    code: i64,
    msg: String,                     // owned copy of the message (std/str, memory.md §4a)
    at: Location,                    // source span: std/meta's Location { file, line, col }, filled by new_at or errobj.here (Q153)
    cause: Option(own(ErrObj)),
}
```

- `ErrObj` (anchor, Q126): a plain struct, not GC-backed and not GC-carrying (`language.md` §11.4), so it may hold owners. Fields are private (no `pub`), so it is built only through the functions below.
  - Owner: not `Copy`, not `Zeroable`. It needs a drop through `msg`: dropping it drops its fields in reverse order, the cause chain first, then `msg` (`memory.md` §4a; anchor: "drops the message and the cause chain in reverse field order"). Drop of a long chain recurses once per link.
  - `Send` and `Sync` structurally: `i64`, `String`, `Location` (`str(static)` and two `u32`), `Option(own(ErrObj))` are all `Send`/`Sync` (`concurrency.md` §3). Not GC-carrying.
  - It is recursive only through `own(ErrObj)` (a pointer), so its size is fixed.

## Requirements

The module declares no requirement. Satisfactions, all legal under `rules.md` H.3:

- `Error(ErrObj)` (anchor; place 2, the head type is declared here): `message` returns `self.msg.as_str()`, a `str(a)` with the receiver's lifetime.
- `satisfy(F: type) ErrFrom(own(ErrObj), F) where Error(F)` (Q138, Q169): legal here because peeling `own` reaches the head type `ErrObj`, declared in this unit (place 2). Its `from_err` stores `ErrObj.from_error(&f)`. A user `ErrFrom(own(ErrObj), X)` is E507 in a user unit (neither `ErrFrom`'s nor `ErrObj`'s).
- There is no `ErrFrom(own(ErrObj), X)` other than this generic one, so no overlap arises (`rules.md` H.2 ignores `where`, and H.3 places any such satisfaction in this unit anyway).
- **Identity `?` needs no `ErrFrom` (Q126, Q169).** On `Result(_, own(ErrObj))` in a function returning `Result(_, own(ErrObj))`, `?` does not convert: Q126 converts only when `F` differs from `E`, and that check is a type comparison made before any satisfaction lookup (`errors.md` §2.2, `language.md` Q126). The generic satisfaction above, which would have `F = own(ErrObj)` require `Error(own(ErrObj))`, is never consulted for the identity case.
- **How the library's errors reach an application error (the plumbing).** (1) `ErrFrom(E, F)` is legal only in the unit of the target error `E` or of the head of the first argument, which for a library `F` into a user `E` is always the user's unit (`errors.md` §2.3 shows it). (2) For an application whose `E` is `own(ErrObj)`, the generic satisfaction above stores `from_error(&e)` of any `Error` value; the explicit form is `ErrObj.from_error(&e)` (new), which stores the `message` of any `Error` value (loses the structured value; the `code` is 0), and `ErrObj.from_errno` for C errors. (3) The binding-backed I/O modules (`std/fs`, `std/os`, `std/process`, `std/net`) share `IoErr` so `?` between them needs no conversion; `NetErr` is converted to `IoErr` with `NetErr.to_io`. (4) `Result(T, F)` with `where Error(F)` generic code needs only `message` (`std/error`).

## Functions and methods

### As anchored (`errors.md` §3, Q126)

```
pub fn ErrObj.new(a: lifetime, code: i64, msg: str(a)) -> own(ErrObj);
pub fn ErrObj.with_cause(self: own(ErrObj), c: own(ErrObj)) -> own(ErrObj);
pub fn ErrObj.message(a: lifetime, self: ref(a, ErrObj)) -> str(a);
```

- `new(code, msg)`: copies `msg` into a `String` (`String.from_str`) and allocates the object with `box` (`language.md` §11.2); allocation failure traps. A plain function cannot see its caller (no `track_caller` in v1, `language.md` §3.5, Q153), so `new` records an empty span (`file` is `""`, `line` and `col` 0); use `new_at`, or the `comptime fn` front-end `errobj.here(code, msg)`, which expands to `ErrObj.new_at(code, msg, Location { file: file(), line: line(), col: meta.column() })` at the call site (L-errobj-1). Two allocations (message, object), O(len(msg)).
- `with_cause(c)`: consumes `self` and `c`, links `c` as the cause, and returns the same object. (new, anchor says only "chains a cause") If `self` already has a cause, `c` is appended at the end of the existing chain, so no cause is lost (group C, L-errobj-2). O(1) without an existing cause, otherwise O(depth of the chain).
- `message`: the `Error` operation for `ErrObj`; O(1), no allocation.

### (new) Construction and accessors

```
pub fn ErrObj.new_at(a: lifetime, code: i64, msg: str(a), at: Location) -> own(ErrObj);
pub comptime fn here(code: expr, msg: expr) -> expr;   // front-end: new_at with the position of the call (Q153)
pub fn ErrObj.from_error(T: type, e: &T) -> own(ErrObj) where Error(T);
pub fn ErrObj.from_errno(code: c_int) -> own(ErrObj);
pub fn ErrObj.code(self: &ErrObj) -> i64;
pub fn ErrObj.file(self: &ErrObj) -> str(static);
pub fn ErrObj.line(self: &ErrObj) -> u32;
pub fn ErrObj.cause(a: lifetime, self: ref(a, ErrObj)) -> Option(ref(a, ErrObj));
```

- `new_at`: as `new` with the given `Location` (declared once in `std/meta`, imported here, Q153). `from_error(e)`: a new object with `code` 0, a copy of `e.message()` as `msg`, and an empty span (`file` is `""`, `line` and `col` 0); lets any `Error` value be stored as an `ErrObj` without a satisfaction of `ErrFrom`.
- `here(code, msg)` (Q153, renamed from `error.here`, Q169): an `comptime fn` front-end; the call `errobj.here(1, "bad")` is `ErrObj.new_at(1, "bad", Location { ... })` with the position of the outermost run-time call of the expansion.
- `from_errno(code)`: `code` as `i64`, and `msg` a copy of the platform's text for that `errno` value (C `strerror`; `"Unknown error N"` forms are platform text). Allocates. `std/error`'s `Errno.message` is the allocation-free short form.
- `code`, `file`, `line`: field reads (`file` and `line` read `at.file` and `at.line`). `cause`: a shared borrow of the next link, `None` at the end. O(1).

## Errors

- The module returns no `Result`. `ErrObj` is an error *carrier*; construction failures are allocation traps (`language.md` §14.4).
- Contract failures trap: none apart from allocation.
- Diagnostics raised by misuse: **E505** (`?` into `own(ErrObj)` from an `F` without an `Error` satisfaction), **E002** (use of an `own(ErrObj)` after `with_cause` or a move), **E010** (a function returning a `message` `str` not tied to its error), **E507** (an `ErrFrom(own(ErrObj), X)` satisfaction written in a user unit), **E003** (calling a `self: ^` method through a shared borrow).

## Safety

- No `unsafe` in the public API. Internally: allocation of the object and message (`box`, `String`).
- Invariants: `msg` is a valid owned `String` for the object's life; `cause` links form a finite chain owned exclusively (no sharing, `own`); `file` is `str(static)`; the `str(a)` of `message` is tied to the receiver, so it cannot outlive the error or outlast a mutation of it.

## C lowering and platform

- `ErrObj` lowers to a struct of `int64_t`, the `String` struct, the `Location` struct (a `str` struct and two `uint32_t`), and a nullable pointer for `Option(own(ErrObj))`; allocation by `calloc`/`free` (`language.md` §11.2).
- `from_errno` uses `strerror` (C99 `<string.h>`; not thread-safe in C99), or `strerror_r` on targets that have it through the platform layer.
- Freestanding: needs an allocator and `std/str`, so it is available wherever Tier 2 is.

## Examples

```
use errobj = include(std/errobj.sc);
use text = include(std/str.sc);

fn load(path: str) -> i32 or own(errobj.ErrObj) {
    const cpath = text.CString.from_str(path) or else (_) {
        return Err(errobj.here(22, "path contains a NUL byte"));
    };
    return Ok(0);
}

fn chain() -> own(errobj.ErrObj) {
    const low  = errobj.ErrObj.from_errno(2);                 // "No such file or directory" (platform text)
    const high = errobj.ErrObj.new(1, "cannot load config");
    return high.with_cause(low);
}

fn forward() -> i32 or own(errobj.ErrObj) {
    const v = load("a.txt")?;                                  // identity: E is own(ErrObj), no ErrFrom consulted
    const w = text.CString.from_str("b")?;                     // NulErr -> own(ErrObj) through the generic ErrFrom
    return Ok(v);
}

fn report(e: &errobj.ErrObj) {
    var cur: Option(&errobj.ErrObj) = Some(e);                // follow the chain
    while true {
        match cur {
            Some(x) => { /* x.message() */ cur = x.cause(); }
            None => { break; }
        }
    }
}
```

## Open questions

- **L-errobj-1** (was L-error-2) `ErrObj.new` records "source span, from `file()` and `line()`" (`errors.md` §3). **Resolved (Q153, Q169):** a plain function cannot see its caller, so `ErrObj.new_at(code, msg, at: Location)` takes the span explicitly and the `comptime fn` front-end `errobj.here(code, msg)` (was `error.here`) fills it from `file()`, `line()` and `meta.column()` at the call site; `Location` is declared once in `std/meta`; `line()` is `u32`; `errors.md` §3 is updated.
- **L-errobj-2** (was L-error-3) **Resolved (group C):** `with_cause` on an object that already has a cause appends at the end of the chain (option b), lossless. `with_cause` on an object that already has a cause: (a) replace and drop the old cause (this file); (b) append at the end of the chain (O(depth), lossless). The anchor says only "chains a cause". Recommend (b).
- **L-errobj-3** (was part of L-error-4) Conversions into `own(ErrObj)`: `?` needs `ErrFrom(own(ErrObj), F)`. **Resolved (Q138, Q169):** the head type is found by peeling `own`, so `satisfy(F: type) ErrFrom(own(ErrObj), F) where Error(F)` has head `ErrObj` and is legal in `std/errobj` (place 2); a user `ErrFrom(own(ErrObj), X)` is E507 in a user unit. The identity conversion needs none (a type comparison before satisfaction lookup, Q126, Q169).
