# std/fmt: type-safe, allocation-free formatting

Date: 2026-12-05
Status: Candidate (proposal; this file is the only specification)
Tier: 1 (freestanding)
Anchor: none (`trap` message and C-string rules of `spec/language.md` §4.4, §14.4 are context only)
Depends on: `std/rw` (`Writer`, `IoErr`, `SliceWriter`, Q171), `std/error` (the `Error` requirement; only `std/error`, not `std/errobj`, Q169), `std/utf8` (character counting and escapes)
Replaces: `<stdio.h>` `snprintf`, `sprintf`, `fprintf` and the `printf` family

## Purpose and scope

`std/fmt` turns values into text without a format string. A type opts in by satisfying `Format(T)`; text goes to any `Writer` (`std/rw`), which is anything that accepts bytes. There is no `%` mini-language, no varargs and no run-time interpretation of a format string, so none of the C format-string faults (wrong conversion for the argument type, missing arguments, `%n`, locale dependence, buffer overflow) can occur: a mismatched value is a compile error (E505) and a full destination is a returned error, never memory corruption or silent truncation.

Core operations need no allocation, no heap, no OS and no `libc`: the module writes into a caller buffer or any `W` with `Writer(W)` (`std/rw`, Q171). Growable destinations (`String`, `Vec(u8)`) satisfy `Writer` in `std/str` and `std/vec`, and console or file output is a `Writer` of `std/io` and `std/fs`; there is no separate sink requirement; see §Requirements and L-fmt-2, L-fmt-3 (both resolved).

Not here: parsing (`std/json`, `std/str`), locale and time formatting (`std/time`), `printf`-compatible output. Whole-line console output is `std/io`.

## Import

```
use fmt = include(std/fmt.sc);
```

Qualified names `fmt.Format`, `fmt.Formatter`, `fmt.FmtSpec`, `fmt.FmtErr`, `fmt.format_to_slice`, and so on. A type's `Format` satisfaction is written `satisfy fmt.Format(T) { const fmt = ...; }`.

## Types

```
pragma(non_exhaustive)
pub enum FmtErr { Full, Sink(IoErr) }
pub enum Align { Left, Right, Center }
pub enum FmtKind { Display, Debug, LowerHex, UpperHex, Binary, Octal, Fixed, Exp, UpperExp }

pub struct FmtSpec {
    pub kind: FmtKind, pub fill: char, pub align: Option(Align),
    pub width: usize, pub precision: Option(usize),
    pub plus: bool, pub alt: bool, pub zero: bool,
}

pub struct Formatter(a: lifetime) {
    sink: dyn_mut(a, Writer), spec: FmtSpec, written: usize,
}

pub struct CountWriter { n: usize }
```

- **`FmtErr`**: `Full` means a fixed buffer ran out of room (produced only by `format_to_slice*` and `format_to_str`, which map the `WriteZero` of a `SliceWriter` to it); `Sink(e)` carries the `IoErr` that the writer returned (a closed file, an I/O error, `OutOfMemory` from a `String`; Q171). `Copy`, `Zeroable` (zero is `Full`), `Send`, `Sync`, a tagged union with one payload, not an owner. Satisfies `Error` and `Format`. `FmtErr` is declared `pragma(non_exhaustive)` (Q173): outside this unit a `match` on it needs a `default` arm (E322), and variants are only appended (`lib/README.md` Conventions, `rw.md` library policy).
- **`Align`, `FmtKind`**: plain enums, `Copy`, `Zeroable`, `Send`, `Sync`. The kind selects the rendering; a kind a type does not support formats as `Display` (it never fails and never traps).
- **`FmtSpec`**: `Copy`, `Send`, `Sync`, not an owner. It is `Zeroable` structurally but the zero value (fill U+0000) is not the default; use `FmtSpec.new()`. `align: None` means the type's own default (left for text, right for numbers). `plus` forces a sign on non-negative numbers, `alt` selects the alternate form (`0x`, `0b`, `0o` prefixes; Debug of aggregates on one line stays unchanged), `zero` pads numbers with `0` after the sign and prefix (ignored when `align` is set explicitly, and for non-finite floats).
- **`Formatter(a)`**: the state of one formatting run. It holds an exclusive trait object for the sink (`dyn_mut(a, Writer)`, `spec/generics.md` §5: two words, a static vtable, no allocation), the current `FmtSpec` and a byte count. It is not `Copy` (the trait object is exclusive), not `Zeroable`, has no `Drop`, is not an owner, is neither `Send` nor `Sync` (the sink type is erased with no bound), and is covariant in `a`. Fields are private.
- **`CountWriter`**: a `Writer` that counts bytes and stores nothing. `Copy`, `Zeroable`, `Send`, `Sync`.
- The buffer writer is `rw.SliceWriter` (was `SliceSink`, Q171); `fmt` declares no other destination type.

C layout: ordinary structs; `Formatter` is `{ struct { void *data; const Writer_vtable *vt; } sink; FmtSpec spec; size_t written; }`; `FmtSpec` and the enums contain no pointers.

## Requirements

```
pub requirement Format(T: type) {
    fn fmt(self: &T, f: ^Formatter(_)) -> Result(void, FmtErr);
}
```

**Destinations (Q171).** There is no `FmtSink` requirement: a destination is any `W` with `Writer(W)` (`std/rw`). The formatter writes each piece with `rw.write_all`, so on `Ok` all of the bytes were accepted; on `Err(e)` an unspecified prefix may have been accepted and the writer may be unusable, and `fmt` returns `Err(FmtErr.Sink(e))`. `Writer` is object-safe (`Self` only as the receiver, `spec/generics.md` §5), which is what lets `Formatter` hold a `dyn_mut(a, Writer)`. `String` and `Vec(u8)` satisfy `Writer` (an allocation failure is `IoErrKind.OutOfMemory`), so formatting into memory needs no adapter; `flush` is never called by `fmt`. A blanket `FmtSink(W) where Writer(W)` was rejected: it would overlap every other `FmtSink` satisfaction (`rules.md` H.2) and make `FmtSink` an alias of `Writer`.

`Format`: `fmt` writes the textual form of `*self` to `f`, honouring `f.spec()`; it must not read or write through `f` after returning an error, and must restore any spec change it made. No laws.

Satisfactions provided by `std/fmt`:
- `Writer(CountWriter)` (`write` accepts every byte and never fails; `flush` is a no-op; the counter saturates at the largest `usize`). `Writer(SliceWriter(a))` is `std/rw`'s (fails with `WriteZero` when the buffer is exhausted; bytes written before the failure stay in the buffer).
- `Format` for: every integer type including `usize`, `isize` and the `c_*` types; `bool`; `char`; `f32`; `f64`; `str(a)` (`satisfy(a: lifetime) Format(str(a))`); `slice(a, T)` and `[N]T` when `Format(T)` (as `[e0, e1, e2]`, each element formatted with the current spec; `[]` for none); `Option(T)` when `Format(T)` (`None` or `Some(v)`); `ptr(T)` (address as `0x` and lower-case hex digits, `0x0` for null); `FmtErr`. `Format(String)` is written by `std/str` (the head type's unit; delegates to the `str(a)` row, `str.md`). A user type is added by `satisfy Format(T)` in its own unit, or by `std/derive`. Not provided: `Result(T, E)` and tuples (derive), function values, `own(T)` and borrows (format through `&*p` or `&x`; `Format(ref(a, T))` is not provided so that coherence stays simple).
- `std/rw` supplies `SliceWriter`; `std/str` and `std/vec` write `Writer(String)` and `Writer(Vec(u8))` (place 2 of `rules.md` H.3: the unit of the head type); `std/io` and `std/fs` write `Writer` for their streams (L-fmt-2, L-fmt-3, resolved). The minimal destination is one `write` and one `flush`.

## Functions and methods

### Entry points

```
pub fn format_to_slice(T: type, buf: ^[]u8, v: &T) -> Result(usize, FmtErr) where Format(T)
pub fn format_to_slice_with(T: type, buf: ^[]u8, v: &T, spec: FmtSpec) -> Result(usize, FmtErr) where Format(T)
pub fn format_to_str(T: type, a: lifetime, buf: slice_mut(a, u8), v: &T) -> Result(str(a), FmtErr) where Format(T)
pub fn format_len(T: type, v: &T) -> usize where Format(T)
pub fn format_len_with(T: type, v: &T, spec: FmtSpec) -> usize where Format(T)
pub fn write(T: type, W: type, w: ^W, v: &T) -> Result(void, FmtErr) where Format(T), Writer(W)
pub fn write_with(T: type, W: type, w: ^W, v: &T, spec: FmtSpec) -> Result(void, FmtErr) where Format(T), Writer(W)
```

- `format_to_slice` formats `*v` with the default spec (`FmtSpec.new()`, kind `Display`) into the start of `buf` and returns the number of bytes written. It formats into an `rw.SliceWriter` over `buf`. If the text does not fit it returns `Err(Full)` (the `WriteZero` of the `SliceWriter` mapped; any other `Sink(e)` cannot occur); the bytes that fitted remain in `buf`, and **no NUL terminator is written and the text is never silently truncated** (the opposite of `snprintf`). `buf` may be longer than the text; bytes beyond the count are untouched.
- `format_to_str` is `format_to_slice` returning the used prefix as `str(a)`, with the lifetime of the buffer. The result is UTF-8 whenever every `Format` satisfaction involved writes UTF-8 (the library ones do, except `str` values that are not UTF-8 themselves, which are copied byte for byte).
- `format_len` runs the formatter on a `CountWriter` and returns the exact byte length the same call would produce, so a caller can size an allocation or buffer first. It performs no write and never fails.
- `write` is the generic form: it builds a `Formatter` on the writer `w` and runs `Format.fmt`. The result is `Err(Sink(e))` exactly when `w` returned `Err(e)` (the writer's `IoErr` is carried unchanged; a full `SliceWriter` gives `Sink` with kind `WriteZero`, and only the `format_to_slice*` entry points turn that into `Full`).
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
pub fn Formatter(a: lifetime).new(W: type, w: mut(a, W)) -> Formatter(a) where Writer(W)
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

- `Formatter.new` borrows the writer exclusively for `a` and the byte count starts at 0; the raw output operations below are `rw.write_all` on it, and a writer error `e` becomes `FmtErr.Sink(e)`. A `Formatter` can write several values in sequence: `f.write_str("(")?; f.put(&x)?; f.write_str(", ")?; f.put(&y)?; f.write_str(")")?;`. This is how a user `fmt` and any multi-part message is written (no format string; L-fmt-1).
- `write_str`, `write_bytes`, `write_char`: raw output; width, fill and precision are not applied. `write_char` encodes the scalar value as UTF-8 (1 to 4 bytes). `write_repeat` writes `n` copies of `c`.
- `pad(s)`: Display of text. If `precision` is `Some(p)` only the first `p` characters of `s` are kept (characters are Unicode scalar values as decoded by `std/utf8`; each invalid byte counts as one character and is copied unchanged); then the result is padded to `width` characters with `fill`, placed by `align` (default left; `Center` puts the extra fill on the right). Width counts characters, not bytes or display columns.
- `pad_number(sign, prefix, digits)`: the common tail of numeric `Format` satisfactions. Writes `sign`, `prefix`, then `digits`, padded to `width`: with `zero` set and no explicit `align`, zeros go between the prefix and the digits; otherwise `fill` is placed by `align` (default right).
- `put(v)` is `Format.fmt(v, f)` with the current spec; `put_with` runs it with `spec` and restores the previous spec afterwards, also on error. A `Format` satisfaction for an aggregate calls `put` for its fields.
- No method allocates. All traps: none (`write_repeat` with a huge `n` simply writes `n` characters, bounded by the sink). Not cancellation points.

### Rendering rules of the provided satisfactions (normative)

- **Integers.** `Display`: base 10, `-` for negatives, `+` when `plus` and non-negative, no grouping, `MIN` of a signed type prints exactly. `LowerHex`/`UpperHex`/`Binary`/`Octal`: the unsigned digits of the value read as the type's own width in two's complement (so `-1_i8` is `ff`), with the prefix `0x`/`0x`/`0b`/`0o` when `alt` (upper case digits and `0x` for `UpperHex`). `precision` is ignored. `Debug` is `Display`.
- **Floats** (`f32` and `f64`, with the type's own precision). Results are exact and do not depend on the platform or the C locale: conversion uses the exact binary value, never `printf`. NaN prints `NaN` (its sign is not shown), infinities `inf` and `-inf` (`+inf` with `plus`); zero-padding does not apply to them. Negative zero prints `-0.0`.
  - `Display` and `Debug` without `precision` (**normative, group C, L-fmt-6**): the digits are the **shortest** decimal digit string that reads back to the same value; among the shortest candidates, the one **closest to the exact binary value**; on an exact tie, the one whose last digit is **even**. This is the Steele-White/Ryu definition; an implementation may use Ryu, Grisu with exact fallback or Dragonbox, and every implementation must produce the same digits. Fixed notation when `1e-5 <= |x| < 1e16`, `d.ddd` with the shortest digits; scientific notation outside that range, `d.ddde<exp>`, with `e` lowercase, no `+` and no leading zeros in the exponent (`1e16`, `1.5e-7`). An integral value in fixed notation keeps `.0` (`1.0`, `100.0`, `-0.0`), in `Display` as in `Debug`; scientific notation has no `.0` (`1e16`). Special values: `-0.0`, `inf`, `-inf`, `NaN`. **Round trip (Q179):** because the digit string is the shortest one that reads back to the same value (a Ryu-like algorithm; no `printf`), `std/num`'s `parse_f64` (`parse_f32` for `f32`) maps it back to the same value bit for bit, `-0.0` included, for every non-NaN `x`: `parse_f64(format(x)) == Ok(x)`. The property crosses the two modules and is checked by the libsafec conformance tests, not stated as a `law` (a law may not mention floats, `rules.md` C.5); infinities print as `inf` and `-inf`, which `parse_f64` accepts (`num.md` 6.3).
  - `Fixed`, and `Display` with `precision = Some(p)`: decimal notation with exactly `p` digits after the point (none and no point when `p == 0`), correctly rounded from the exact binary value, ties to even (an explicit precision is never derived from the shortest digits).
  - `Exp`/`UpperExp`: `d.ddde<exp>` (`E` for `UpperExp`); with `precision = Some(p)` exactly `p` fraction digits, otherwise the shortest digits.
  - Implementation constraint: no allocation; the exact conversion uses a fixed work area on the stack of at most 1100 decimal digits plus bookkeeping (about 1.3 KiB for `f64`); precision beyond the exact expansion is zero-filled while streaming.
- **`bool`**: `true` / `false`, padded like text. **`char`**: `Display` its UTF-8 encoding; `Debug` quoted with `'` and escapes `\n \r \t \0 \\ \' \xNN` (control characters below U+0020 and U+007F as `\xNN`, all else literal).
- **`str(a)`**: `Display` through `pad` (bytes copied as they are, no UTF-8 check); `Debug` quoted with `"`, escapes `\n \r \t \0 \\ \"`, other bytes below 0x20, 0x7F, and any byte that is not part of a valid UTF-8 sequence as `\xNN`; valid multi-byte sequences literal.
- **Slices and arrays**: `[`, elements separated by `, `, `]`, each element through `put` with the current spec. **`Option(T)`**: `None` or `Some(` element `)`.

## Errors

- `FmtErr` as above, with `satisfy Error(FmtErr)`: `message` returns `"destination full"` for `Full` and `"sink failed"` for `Sink` (`str(static)`, accepted as `str(a)`).
- Compile-time diagnostics: E505 (no `Format(T)` for the value's type, or no `Writer(W)` for the destination), E300 (a value passed by value where `&T` is expected), E001 (a second use of the sink while a `Formatter` borrows it).
- Contract violations: none are possible; every operation is total. The module never traps and never calls `trap`/`unreachable` on user input.

## Safety

The module has a small `unsafe` surface, internal only: printing a `ptr(T)` converts the address to an integer; `format_to_str` builds a `str(a)` over bytes it has just written (the safe API guarantees `len <= buf.len` and the lifetime `a` of `buf`); `Formatter.new` coerces `mut(a, W)` to the trait object, which is safe by `spec/generics.md` §5. Invariants relied on: `SliceWriter.len <= buf.len` at all times (`rw.md`); a `Formatter` never outlives its writer borrow `a`.

No `unsafe satisfy`.

## C lowering and platform

- Pure C99, no `<stdio.h>`, no `snprintf`, no `<locale.h>`, no variadic calls: everything is integer arithmetic and, for floats, big-integer arithmetic on a stack array, so results are identical on every target and independent of the C locale and of `FLT_EVAL_METHOD`.
- The writer call is one indirect call through the trait-object vtable per `Writer.write`. The dispatch is named in the type (`dyn_mut`), as `spec/rules.md` H.6 requires for run-time dispatch in static code; `spec/dyn.md` §5 (design rule 5, Q154) lists trait-object vtables among the indirect calls a static file may contain (L-fmt-5).
- Output of a program is buffered by `std/io`, not here; nothing in `std/fmt` touches a file or a stream.
- Freestanding targets: all functions available; no startup cost; no `errno`.

## Examples

```
use fmt = include(std/fmt.sc);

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
    var hex: [8]u8 = [..];
    const spec = fmt.FmtSpec.of(fmt.FmtKind.LowerHex).with_width(8).with_flags(false, false, true);
    const mask: u32 = 255;
    const m = fmt.format_to_slice_with(^hex[..], &mask, spec) or 0;   // "000000ff"
    return (n + need + m) as i32;
}
```

## Open questions

- **L-fmt-1.** Composing several values in one expression. **Partly resolved (Q167):** `comptime fn` now has rest parameters, so variadic macros exist; `std/io`'s `print`/`println` use them (arguments separated by spaces, default `Display` each). Still open: a template macro (`fmt.write_fmt(sink, "x = {}, y = {:x}", x, y)`) that checks a literal template against the argument types at compile time and expands to the builder calls; recommended as a follow-up on the same mechanism.
- **L-fmt-2.** Home of the allocating helpers. Resolved in consistency pass: `String` is in `std/str` (Tier 2) and `std/fmt` is Tier 1, so `std/str` declares `String.format(T, v: &T) -> String`, `String.try_format(...) -> Result(String, FmtErr)` and `satisfy Writer(String)`, and `std/vec` declares `satisfy Writer(Vec(u8))` (both written in `str.md` and `vec.md`, marked (new); `FmtSink` became `Writer`, Q171). Consequence recorded in `OPEN-QUESTIONS.md` (B): `std/str` depends on `std/fmt` (Tier 1), which would have extended the `std/error` / `std/str` cycle of L-error-1. **Resolved (Q169):** the cycle is gone: `std/error` imports nothing beyond the prelude, `std/fmt` imports `std/rw`, `std/error` and `std/utf8`, and `ErrObj` lives in the Tier 2 `std/errobj`, which imports `std/str`; with Q171 the graph is `error` <- `rw` <- `fmt` <- `str` <- `errobj` (`vec` imports `rw`, `error`), with no cycle.
- **L-fmt-3.** **Resolved (Q171):** `FmtSink` and `IoSink` are dropped. `Writer` moved to the Tier 1 `std/rw`, and `std/fmt` formats into any `W` with `Writer(W)`; `FmtErr.Sink(IoErr)` carries the writer's error. Console output of formatted values is the variadic `io.print`/`io.println` family (Q167, `io.md` §6.1), or `fmt.write(^w, &v)` for one value into any writer.
- **L-fmt-4.** **Resolved (Q154):** elision applies to requirement operation signatures (each elided lifetime is a fresh parameter of the operation), so `f: ^Formatter(_)` is legal (`spec/generics.md` §4, `spec/rules.md` B.3).
- **L-fmt-5.** **Resolved (Q154):** the destination is a trait object (`dyn_mut(a, Writer)` since Q171, was `FmtSink`; which object safety now admits); `spec/dyn.md` §5 now says a static file's only indirect calls go through function values, closures and trait-object vtables, which carry no type identity. The generic alternative `fn fmt(S: type, ...)` was not adopted.
- **L-fmt-6.** Normativity of float output: the shortest-digit rule and the 1e-5 / 1e16 notation thresholds are chosen here, not derived from the language documents. Needs review; if kept, a conforming algorithm (Ryu/Grisu with exact fallback) should be named in the C-lowering notes. **Resolved (group C):** the rule is normative, defined as the Steele-White/Ryu shortest-closest-even-tie digit string with fixed notation for `1e-5 <= |x| < 1e16`; Ryu, Grisu-exact and Dragonbox are valid implementations and must agree (see Floats above).
- **L-fmt-7.** **Resolved (Q160):** `trap(msg: str(a))` takes any lifetime, so `std/assert` formats the values into a stack buffer with a `SliceWriter` (`rw.md`, Q171) and traps with the written bytes (`assert.md`, L-assert-5); the trap routine writes them with `fwrite`, escaped and truncated (`language.md` §14.4).
