# std/fmt: type-safe, allocation-free formatting

Date: 2026-12-05
Status: Candidate (proposal; this file is the only specification)
Tier: 1 (freestanding)
Anchor: none (`trap` message and C-string rules of `spec/language.md` §4.4, §14.4 are context only)
Depends on: `std/error` (the `Error` requirement), `std/utf8` (character counting and escapes)
Replaces: `<stdio.h>` `snprintf`, `sprintf`, `fprintf` and the `printf` family

## Purpose and scope

`std/fmt` turns values into text without a format string. A type opts in by satisfying `Format(T)`; text goes to a *sink*, which is anything that accepts bytes. There is no `%` mini-language, no varargs and no run-time interpretation of a format string, so none of the C format-string faults (wrong conversion for the argument type, missing arguments, `%n`, locale dependence, buffer overflow) can occur: a mismatched value is a compile error (E505) and a full destination is a returned error, never memory corruption or silent truncation.

Core operations need no allocation, no heap, no OS and no `libc`: the module writes into a caller buffer or any `FmtSink`. Growable destinations (`String`, `Vec(u8)`) and console or file output are provided by `std/str` and `std/vec` (which satisfy `FmtSink` for `String` and `Vec(u8)`) and `std/io` (the `IoSink` adapter and `io.write_fmt` make any `Writer` a destination); see §Requirements and L-fmt-2, L-fmt-3 (both resolved).

Not here: parsing (`std/json`, `std/str`), locale and time formatting (`std/time`), `printf`-compatible output. Whole-line console output is `std/io`.

## Import

```
use fmt = include("std/fmt.sc");
```

Qualified names `fmt.Format`, `fmt.FmtSink`, `fmt.Formatter`, `fmt.FmtSpec`, `fmt.FmtErr`, `fmt.format_to_slice`, and so on. A type's `Format` satisfaction is written `satisfy fmt.Format(T) { const fmt = ...; }`.

## Types

```
pub enum FmtErr { Full, Sink }
pub enum Align { Left, Right, Center }
pub enum FmtKind { Display, Debug, LowerHex, UpperHex, Binary, Octal, Fixed, Exp, UpperExp }

pub struct FmtSpec {
    pub kind: FmtKind, pub fill: char, pub align: Option(Align),
    pub width: usize, pub precision: Option(usize),
    pub plus: bool, pub alt: bool, pub zero: bool,
}

pub struct Formatter(a: lifetime) {
    sink: dyn_mut(a, FmtSink), spec: FmtSpec, written: usize,
}

pub struct SliceSink(a: lifetime) { buf: slice_mut(a, u8), len: usize }
pub struct CountSink { n: usize }
```

- **`FmtErr`**: `Full` means the destination ran out of room; `Sink` means the sink failed for its own reason (a closed file, an I/O error). `Copy`, `Zeroable` (zero is `Full`), `Send`, `Sync`, plain enum, not an owner. Satisfies `Error` and `Format`.
- **`Align`, `FmtKind`**: plain enums, `Copy`, `Zeroable`, `Send`, `Sync`. The kind selects the rendering; a kind a type does not support formats as `Display` (it never fails and never traps).
- **`FmtSpec`**: `Copy`, `Send`, `Sync`, not an owner. It is `Zeroable` structurally but the zero value (fill U+0000) is not the default; use `FmtSpec.new()`. `align: None` means the type's own default (left for text, right for numbers). `plus` forces a sign on non-negative numbers, `alt` selects the alternate form (`0x`, `0b`, `0o` prefixes; Debug of aggregates on one line stays unchanged), `zero` pads numbers with `0` after the sign and prefix (ignored when `align` is set explicitly, and for non-finite floats).
- **`Formatter(a)`**: the state of one formatting run. It holds an exclusive trait object for the sink (`dyn_mut(a, FmtSink)`, `spec/generics.md` §5: two words, a static vtable, no allocation), the current `FmtSpec` and a byte count. It is not `Copy` (the trait object is exclusive), not `Zeroable`, has no `Drop`, is not an owner, is neither `Send` nor `Sync` (the sink type is erased with no bound), and is covariant in `a`. Fields are private.
- **`SliceSink(a)`**: writes into a caller buffer: `buf` is the destination, `len` the bytes written so far (`len <= buf.len`). Not `Copy` (an exclusive view), `Send` (an exclusive view of `u8`), and `Sync`.
- **`CountSink`**: counts bytes and stores nothing. `Copy`, `Zeroable`, `Send`, `Sync`.

C layout: ordinary structs; `Formatter` is `{ struct { void *data; const FmtSink_vtable *vt; } sink; FmtSpec spec; size_t written; }`; `FmtSpec` and the enums contain no pointers.

## Requirements

```
pub requirement FmtSink(S: type) {
    fn write_bytes(self: mut(S), b: []u8) -> Result(void, FmtErr);
}

pub requirement Format(T: type) {
    fn fmt(self: &T, f: ^Formatter(_)) -> Result(void, FmtErr);
}
```

`FmtSink`: `write_bytes` appends `b` to the destination. On `Ok` all of `b` was accepted; on `Err` an unspecified prefix of `b` may have been accepted and the sink may be unusable. `T` appears only as the receiver, so `FmtSink` is object-safe (`spec/generics.md` §5). It has no laws (output is not expressible in the proposition language).

`Format`: `fmt` writes the textual form of `*self` to `f`, honouring `f.spec()`; it must not read or write through `f` after returning an error, and must restore any spec change it made. No laws.

Satisfactions provided by `std/fmt`:
- `FmtSink(SliceSink(a))` (fails with `Full` when `buf` is exhausted; bytes written before the failure stay in the buffer) and `FmtSink(CountSink)` (never fails; the counter saturates at the largest `usize`).
- `Format` for: every integer type including `usize`, `isize` and the `c_*` types; `bool`; `char`; `f32`; `f64`; `str(a)` (`satisfy(a: lifetime) Format(str(a))`); `slice(a, T)` and `[N]T` when `Format(T)` (as `[e0, e1, e2]`, each element formatted with the current spec; `[]` for none); `Option(T)` when `Format(T)` (`None` or `Some(v)`); `ptr(T)` (address as `0x` and lower-case hex digits, `0x0` for null); `FmtErr`. A user type is added by `satisfy Format(T)` in its own unit, or by `std/derive`. Not provided: `Result(T, E)` and tuples (derive), function values, `own(T)` and borrows (format through `&*p` or `&x`; `Format(ref(a, T))` is not provided so that coherence stays simple).
- `std/io` supplies the bridge from a `Writer` (`IoSink`, `io.write_fmt`); `std/str` and `std/vec` supply growable sinks (`FmtSink(String)`, `FmtSink(Vec(u8))`) (L-fmt-2, L-fmt-3, resolved). Because `FmtSink` takes only `write_bytes`, the minimal sink is one function.

**How `std/io`'s `Writer` satisfies `FmtSink` (cross-module coordination).** `std/io` declares `Writer` (candidate, `spec/stdlib.md` §4). `FmtSink` is deliberately smaller than `Writer`: no `flush`, no byte count, and its error is `FmtErr`. The bridge belongs to `std/io`, because a satisfaction may be written only in the unit of the requirement or of the head type of its first argument (`spec/rules.md` H.3), and `std/fmt` (Tier 1) must not depend on `std/io` (Tier 3):

```
// in std/io (`io.md` §4, agreed in the consistency pass)
pub struct IoSink(a: lifetime, W: type) { /* private: w: mut(a, W), err: Option(IoErr) */ }
satisfy(a: lifetime, W: type) fmt.FmtSink(IoSink(a, W)) where Writer(W) { const write_bytes = IoSink(a, W).write_bytes; }
pub fn write_fmt(T: type, W: type, w: mut(W), v: &T) -> Result(void, IoErr) where Writer(W), fmt.Format(T);
```

`IoSink.write_bytes` is `write_all` on the borrowed writer: on failure it remembers the `IoErr` and returns `Err(FmtErr.Sink)`; `IoSink.take_err` retrieves the real error, and `io.write_fmt` does that for the caller. This is the only bridge: `std/io` writes no per-type `FmtSink` satisfaction (`Stdout`, `File`, `BufWriter`), they all go through `IoSink`. The satisfactions for in-memory destinations are `FmtSink(Vec(u8))` in `std/vec` and `FmtSink(String)` in `std/str` (place 2 of `rules.md` H.3: the unit of the head type), see L-fmt-2.

## Functions and methods

### Entry points

```
pub fn format_to_slice(T: type, buf: ^[]u8, v: &T) -> Result(usize, FmtErr) where Format(T)
pub fn format_to_slice_with(T: type, buf: ^[]u8, v: &T, spec: FmtSpec) -> Result(usize, FmtErr) where Format(T)
pub fn format_to_str(T: type, a: lifetime, buf: slice_mut(a, u8), v: &T) -> Result(str(a), FmtErr) where Format(T)
pub fn format_len(T: type, v: &T) -> usize where Format(T)
pub fn format_len_with(T: type, v: &T, spec: FmtSpec) -> usize where Format(T)
pub fn write(T: type, S: type, sink: ^S, v: &T) -> Result(void, FmtErr) where Format(T), FmtSink(S)
pub fn write_with(T: type, S: type, sink: ^S, v: &T, spec: FmtSpec) -> Result(void, FmtErr) where Format(T), FmtSink(S)
```

- `format_to_slice` formats `*v` with the default spec (`FmtSpec.new()`, kind `Display`) into the start of `buf` and returns the number of bytes written. If the text does not fit it returns `Err(Full)`; the bytes that fitted remain in `buf`, and **no NUL terminator is written and the text is never silently truncated** (the opposite of `snprintf`). `buf` may be longer than the text; bytes beyond the count are untouched.
- `format_to_str` is `format_to_slice` returning the used prefix as `str(a)`, with the lifetime of the buffer. The result is UTF-8 whenever every `Format` satisfaction involved writes UTF-8 (the library ones do, except `str` values that are not UTF-8 themselves, which are copied byte for byte).
- `format_len` runs the formatter on a `CountSink` and returns the exact byte length the same call would produce, so a caller can size an allocation or buffer first. It performs no write and never fails.
- `write` is the generic form: it builds a `Formatter` on `sink` and runs `Format.fmt`. The result is `Err` exactly when `sink` reported one (the sink's error is returned unchanged). `FmtErr.Full` is what `SliceSink` reports; `Sink` is for every other sink failure.
- `*_with` take an explicit `FmtSpec` for the top-level value.
- All are O(output length) time, allocate nothing, and use bounded stack (floating-point conversion uses up to about 1.3 KiB, see below).

### `FmtSpec`

```
pub fn FmtSpec.new() -> FmtSpec
pub fn FmtSpec.of(kind: FmtKind) -> FmtSpec
pub fn FmtSpec.with_width(self: FmtSpec, width: usize) -> FmtSpec
pub fn FmtSpec.with_precision(self: FmtSpec, p: usize) -> FmtSpec
pub fn FmtSpec.with_fill(self: FmtSpec, fill: char, align: Align) -> FmtSpec
pub fn FmtSpec.with_flags(self: FmtSpec, plus: bool, alt: bool, zero: bool) -> FmtSpec
```

`new()` is `{ Display, ' ', None, 0, None, false, false, false }`; `of(k)` is `new()` with kind `k`; each `with_*` returns a modified copy (no mutation, no allocation, never traps).

### `Formatter`

```
pub fn Formatter(a: lifetime).new(S: type, sink: mut(a, S)) -> Formatter(a) where FmtSink(S)
pub fn Formatter(a: lifetime).spec(self: &Formatter(a)) -> FmtSpec
pub fn Formatter(a: lifetime).set_spec(self: ^Formatter(a), spec: FmtSpec)
pub fn Formatter(a: lifetime).written(self: &Formatter(a)) -> usize
pub fn Formatter(a: lifetime).write_str(self: ^Formatter(a), s: str) -> Result(void, FmtErr)
pub fn Formatter(a: lifetime).write_bytes(self: ^Formatter(a), b: []u8) -> Result(void, FmtErr)
pub fn Formatter(a: lifetime).write_char(self: ^Formatter(a), c: char) -> Result(void, FmtErr)
pub fn Formatter(a: lifetime).write_repeat(self: ^Formatter(a), c: char, n: usize) -> Result(void, FmtErr)
pub fn Formatter(a: lifetime).pad(self: ^Formatter(a), s: str) -> Result(void, FmtErr)
pub fn Formatter(a: lifetime).pad_number(self: ^Formatter(a), sign: str, prefix: str, digits: str) -> Result(void, FmtErr)
pub fn Formatter(a: lifetime).put(T: type, self: ^Formatter(a), v: &T) -> Result(void, FmtErr) where Format(T)
pub fn Formatter(a: lifetime).put_with(T: type, self: ^Formatter(a), v: &T, spec: FmtSpec) -> Result(void, FmtErr) where Format(T)
```

- `Formatter.new` borrows `sink` exclusively for `a` and byte count starts at 0. A `Formatter` can write several values in sequence: `f.write_str("(")?; f.put(&x)?; f.write_str(", ")?; f.put(&y)?; f.write_str(")")?;`. This is how a user `fmt` and any multi-part message is written (no format string; L-fmt-1).
- `write_str`, `write_bytes`, `write_char`: raw output; width, fill and precision are not applied. `write_char` encodes the scalar value as UTF-8 (1 to 4 bytes). `write_repeat` writes `n` copies of `c`.
- `pad(s)`: Display of text. If `precision` is `Some(p)` only the first `p` characters of `s` are kept (characters are Unicode scalar values as decoded by `std/utf8`; each invalid byte counts as one character and is copied unchanged); then the result is padded to `width` characters with `fill`, placed by `align` (default left; `Center` puts the extra fill on the right). Width counts characters, not bytes or display columns.
- `pad_number(sign, prefix, digits)`: the common tail of numeric `Format` satisfactions. Writes `sign`, `prefix`, then `digits`, padded to `width`: with `zero` set and no explicit `align`, zeros go between the prefix and the digits; otherwise `fill` is placed by `align` (default right).
- `put(v)` is `Format.fmt(v, f)` with the current spec; `put_with` runs it with `spec` and restores the previous spec afterwards, also on error. A `Format` satisfaction for an aggregate calls `put` for its fields.
- No method allocates. All traps: none (`write_repeat` with a huge `n` simply writes `n` characters, bounded by the sink). Not cancellation points.

### Rendering rules of the provided satisfactions (normative)

- **Integers.** `Display`: base 10, `-` for negatives, `+` when `plus` and non-negative, no grouping, `MIN` of a signed type prints exactly. `LowerHex`/`UpperHex`/`Binary`/`Octal`: the unsigned digits of the value read as the type's own width in two's complement (so `-1_i8` is `ff`), with the prefix `0x`/`0x`/`0b`/`0o` when `alt` (upper case digits and `0x` for `UpperHex`). `precision` is ignored. `Debug` is `Display`.
- **Floats** (`f32` and `f64`, with the type's own precision). Results are exact and do not depend on the platform or the C locale: conversion uses the exact binary value, never `printf`. NaN prints `NaN` (its sign is not shown), infinities `inf` and `-inf` (`+inf` with `plus`); zero-padding does not apply to them. Negative zero prints `-0`.
  - `Display` and `Debug` without `precision`: the shortest decimal digit string that reads back to the same value (ties to the digit string closest to the exact value). Decimal notation when `1e-5 <= |x| < 1e16`, `d.ddd` with the shortest digits; otherwise exponent notation `d.ddde<exp>` (for example `1e16`, `1.5e-7`; no `+` and no leading zeros in the exponent). `Debug` appends `.0` to an integral decimal-notation value; `Display` does not (`1.0` prints `1` in `Display`, `1.0` in `Debug`).
  - `Fixed`, and `Display` with `precision = Some(p)`: decimal notation with exactly `p` digits after the point (none and no point when `p == 0`), correctly rounded from the exact value, ties to even.
  - `Exp`/`UpperExp`: `d.ddde<exp>` (`E` for `UpperExp`); with `precision = Some(p)` exactly `p` fraction digits, otherwise the shortest digits.
  - Implementation constraint: no allocation; the exact conversion uses a fixed work area on the stack of at most 1100 decimal digits plus bookkeeping (about 1.3 KiB for `f64`); precision beyond the exact expansion is zero-filled while streaming.
- **`bool`**: `true` / `false`, padded like text. **`char`**: `Display` its UTF-8 encoding; `Debug` quoted with `'` and escapes `\n \r \t \0 \\ \' \xNN` (control characters below U+0020 and U+007F as `\xNN`, all else literal).
- **`str(a)`**: `Display` through `pad` (bytes copied as they are, no UTF-8 check); `Debug` quoted with `"`, escapes `\n \r \t \0 \\ \"`, other bytes below 0x20, 0x7F, and any byte that is not part of a valid UTF-8 sequence as `\xNN`; valid multi-byte sequences literal.
- **Slices and arrays**: `[`, elements separated by `, `, `]`, each element through `put` with the current spec. **`Option(T)`**: `None` or `Some(` element `)`.

## Errors

- `FmtErr` as above, with `satisfy Error(FmtErr)`: `message` returns `"destination full"` for `Full` and `"sink failed"` for `Sink` (`str(static)`, accepted as `str(a)`).
- Compile-time diagnostics: E505 (no `Format(T)` for the value's type, or no `FmtSink(S)`), E300 (a value passed by value where `&T` is expected), E001 (a second use of the sink while a `Formatter` borrows it).
- Contract violations: none are possible; every operation is total. The module never traps and never calls `trap`/`unreachable` on user input.

## Safety

The module has a small `unsafe` surface, internal only: printing a `ptr(T)` converts the address to an integer; `format_to_str` builds a `str(a)` over bytes it has just written (the safe API guarantees `len <= buf.len` and the lifetime `a` of `buf`); `Formatter.new` coerces `mut(a, S)` to the trait object, which is safe by `spec/generics.md` §5. Invariants relied on: `SliceSink.len <= buf.len` at all times; a `Formatter` never outlives its sink borrow `a`.

No `unsafe satisfy`.

## C lowering and platform

- Pure C99, no `<stdio.h>`, no `snprintf`, no `<locale.h>`, no variadic calls: everything is integer arithmetic and, for floats, big-integer arithmetic on a stack array, so results are identical on every target and independent of the C locale and of `FLT_EVAL_METHOD`.
- The sink call is one indirect call through the trait-object vtable per `write_bytes`. The dispatch is named in the type (`dyn_mut`), as `spec/rules.md` H.6 requires for run-time dispatch in static code; `spec/dyn.md` §5 (design rule 5) says a static file has "no dynamic dispatch", which must be read as excluding `Dyn` dispatch only (L-fmt-5).
- Output of a program is buffered by `std/io`, not here; nothing in `std/fmt` touches a file or a stream.
- Freestanding targets: all functions available; no startup cost; no `errno`.

## Examples

```
use fmt = include("std/fmt.sc");

struct Point { x: i32, y: i32 }

fn Point.fmt(self: &Point, f: ^fmt.Formatter(_)) -> Result(void, fmt.FmtErr) {
    f.write_str("(")?;  f.put(&self.x)?;
    f.write_str(", ")?; f.put(&self.y)?;
    f.write_str(")")?;
    return Ok();
}
satisfy fmt.Format(Point) { const fmt = Point.fmt; }

fn main() -> i32 {
    var buf: [32]u8;                              // zero-initialised
    const p = Point { x: 3, y: -4 };
    const n = fmt.format_to_slice(^buf[..], &p) or else (e) { return 1; };
    // buf[..n] holds "(3, -4)"; no NUL, no truncation
    const h: f64 = 1.5;
    const need = fmt.format_len(&h);              // 3
    var hex = [8]u8{0, 0, 0, 0, 0, 0, 0, 0};
    const spec = fmt.FmtSpec.of(fmt.FmtKind.LowerHex).with_width(8).with_flags(false, false, true);
    const mask: u32 = 255;
    const m = fmt.format_to_slice_with(^hex[..], &mask, spec) or 0;   // "000000ff"
    return (n + need + m) as i32;
}
```

## Open questions

- **L-fmt-1.** Composing several values in one expression. SafeC has no varargs and no overloading, so a `printf`-like call cannot be an ordinary function. Options: (a) the builder style above (`f.write_str`, `f.put`); (b) a compile-time macro `fn @` that checks a literal template against the argument types and expands to the calls of (a), which keeps "no run-time format string" and gives `fmt.write_fmt(sink, "x = {}, y = {:x}", x, y)`-style code. `fn @` has no variadic parameters yet, so (b) needs either variadics or a single tuple argument. Recommendation: ship (a) now; add (b) with `std/derive`/`std/meta`.
- **L-fmt-2.** Home of the allocating helpers. Resolved in consistency pass: `String` is in `std/str` (Tier 2) and `std/fmt` is Tier 1, so `std/str` declares `String.format(T, v: &T) -> String`, `String.try_format(...) -> Result(String, FmtErr)` and `satisfy FmtSink(String)`, and `std/vec` declares `satisfy FmtSink(Vec(u8))` (both now written in `str.md` and `vec.md`, marked (new)). `std/fmt` states only the requirement. Consequence recorded in `OPEN-QUESTIONS.md` (B): `std/vec` and `std/str` now depend on `std/fmt` (Tier 1, which depends on `std/error`), extending the `std/error` / `std/str` cycle of L-error-1 unless `Error` moves to the prelude.
- **L-fmt-3.** Resolved in consistency pass: `std/io` declares `IoSink(a, W)`, `satisfy FmtSink(IoSink(a, W)) where Writer(W)` and `write_fmt` (`io.md` §4). `Writer`'s all-bytes operation is `io.write_all`; `FmtErr.Sink` is the only information `fmt` needs. `io.println` stays a plain `str` writer (L-io-5); formatted console output is `io.write_fmt(^io.stdout(), &v)`.
- **L-fmt-4.** Lifetime elision in a requirement operation: `f: ^Formatter(_)` relies on `spec/borrow-checker.md` §10.6 treating an elided lifetime argument of a struct in a requirement signature as a fresh parameter. If requirements cannot elide, the operation must be `fn fmt(a: lifetime, b: lifetime, self: ref(b, T), f: mut(b, Formatter(a)))`. Needs confirmation.
- **L-fmt-5.** Dispatch of the sink. A trait object keeps `Format.fmt` non-generic and cheap in code size; the alternative is `fn fmt(S: type, self: &T, f: ^Formatter(S))` with `where FmtSink(S)`, monomorphised per sink (no indirect call, more code). Recommendation: trait object for v1. Conflict to resolve: `spec/dyn.md` §5 states that a static file's C output contains "no dynamic dispatch", while `spec/generics.md` §5 and `spec/rules.md` H.6 define trait objects for static code. `std/fmt` relies on the latter; the former should say "no `Dyn` dispatch and no unnamed dispatch".
- **L-fmt-6.** Normativity of float output: the shortest-digit rule and the 1e-5 / 1e16 notation thresholds are chosen here, not derived from the language documents. Needs review; if kept, a conforming algorithm (Ryu/Grisu with exact fallback) should be named in the C-lowering notes.
- **L-fmt-7.** `trap(msg)` takes only `str(static)`, so `std/assert` and `std/test` cannot print formatted values on failure through `trap`. A failing `assert_eq` could write to a freestanding "panic sink"; see L-assert-5.
