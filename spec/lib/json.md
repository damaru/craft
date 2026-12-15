# std/json: JSON parsing and printing over `Dyn`

- **Date:** 2026-12-05
- **Status:** Specified-anchor. Anchor governs; additions marked **(new)**.
- **Tier:** 2 (allocated, GC binding required: results are `Dyn`).
- **Anchor:** `spec/modules-and-tooling.md` §2 (`std/json` row); `spec/dyn.md` §2 (`Dyn`), §5 (`json.lit` takes a compile-time constant string, expands to `Dyn.map()`/`Dyn.list()` calls, Q141); `spec/errors.md` §2.3 (`json.parse(raw[..])?`); `spec/examples/json_rpc.sc`; `spec/language.md` §3.5 (tokens), §4.4, §11.4.
- **Depends on:** `std/dyn`, `std/str` (`String`), `std/utf8` (validation), `std/error` (`Error`), `std/vec`.
- **Replaces:** third-party C JSON libraries (cJSON, jansson) for the common case.

## 1. Purpose and scope

JSON text (RFC 8259) to `Dyn` and back, plus a compile-time literal form for static files. It does not provide: streaming or SAX parsing, JSON Pointer, schema validation, comments or trailing commas (not JSON), arbitrary-precision numbers, or a typed deserialiser into user structs (`std/derive` may later build one over `Dyn`).

## 2. Import

```
use json = include(std/json.sc);        // json.parse, json.stringify, json.lit(...) ; json_rpc.sc style
include(std/json.sc);                    // parse, stringify, JsonErr, ...
```

A plain include puts the unqualified names `parse` and `stringify` in scope; most programs use the `use json = ...` form of `spec/examples/json_rpc.sc`.

## 3. Types

```
pub enum JsonErrKind {
    UnexpectedEof, UnexpectedChar, BadNumber, BadEscape, BadSurrogate, BadUtf8,
    TooDeep, TrailingData,                                                   // parse errors
    NotSerializable, Cycle                                                   // print errors (try_stringify)
}
pub struct JsonErr { kind: JsonErrKind, offset: usize, line: u32, col: u32 }  // fields pub
pub enum IntOverflow { Float, Error }                                         // (new) integer literal outside i64
pub struct ParseOpts { max_depth: u32, int_overflow: IntOverflow }            // (new) fields pub
```

| Property | `JsonErrKind`, `JsonErr`, `IntOverflow`, `ParseOpts` |
|---|---|
| `Copy`, `Zeroable`, `Send`, `Sync` | yes (plain data; the zero `JsonErrKind` is `UnexpectedEof`) |
| `Drop`, owner, GC-carrying | no |
| C layout | plain C structs/enum, mangled names (`language.md` §6.8) |

`JsonErr` is the error type of `std/json`. `offset` is the byte offset of the offending byte in the input (0-based); `line` and `col` are 1-based, `col` counted in bytes. For print errors `offset`, `line` and `col` are 0. `ParseOpts.max_depth` is the maximum nesting of arrays and objects (default 128, §6.1). `ParseOpts.int_overflow` says what an integer literal outside `i64` becomes: `Float` (the default; nearest `f64`, precision may be lost, as in JavaScript) or `Error` (`BadNumber`). `IntOverflow` is `Copy`, `Zeroable` (zero is `Float`), `Send`, `Sync`.

## 4. Requirements

`JsonErr` satisfies `Error` (`spec/errors.md` §3):

```
satisfy Error(JsonErr) { const message = JsonErr.message; }
pub fn JsonErr.message(a: lifetime, self: ref(a, JsonErr)) -> str(a);     // a str(static) naming the kind, e.g. "unexpected end of input"
```

Users convert it with `satisfy ErrFrom(AppErr, JsonErr) { ... }` (`errors.md` §2.2) to use `?` (`spec/errors.md` §2.3 example). `std/json` declares no other requirement.

## 5. Mapping between JSON and `Dyn`

| JSON | `Dyn` tag | Notes |
|---|---|---|
| `null`, `true`, `false` | `Null`, `Bool` | |
| number with no `.`, `e` or `E` that fits `i64` | `Int` | `-0` parses as `Int(0)` |
| any other number, and an integer literal outside `i64` when `int_overflow` is `Float` | `Float` | converted to the nearest `f64` (round to nearest, ties to even); a literal that overflows to infinity is `BadNumber`; underflow gives 0 or a subnormal |
| string | `Str` (a `DynStr`) | escapes decoded; bytes are UTF-8 |
| array | `List` | element order kept |
| object | `Map` | keys are `Str`; a duplicate key keeps the **last** value at the position of the **first** occurrence |

`Fn` and `Host` values, and non-finite floats (`NaN`, infinities), have no JSON form (§6.2).

## 6. Functions

### 6.1 Parsing

```
pub fn parse(text: []u8) -> Result(Dyn, JsonErr);                                  // anchor
pub fn parse_str(s: str) -> Result(Dyn, JsonErr);                                  // (new) same, over a str
pub fn parse_with(text: []u8, opts: ParseOpts) -> Result(Dyn, JsonErr);            // (new)
pub fn default_opts() -> ParseOpts;                                                // (new) { max_depth: 128, int_overflow: Float }
```

- Grammar: RFC 8259. Whitespace is space, `\t`, `\n`, `\r`. The input holds exactly one value with optional surrounding whitespace; anything else after it is `TrailingData`. An empty input (or only whitespace) is `UnexpectedEof`.
- Numbers follow the RFC grammar exactly: no leading `+`, no leading zeros, no `.5`, no `5.`, no hex, no `NaN`/`Infinity`; a violation is `BadNumber`. An integer literal outside `i64` becomes `Float` (precision may be lost) when `opts.int_overflow` is `Float`, the default, and is `BadNumber` at the literal's offset when it is `Error`.
- Strings: `\" \\ \/ \b \f \n \r \t \uXXXX`; a surrogate pair `\uD83D\uDE00` is combined into one code point; a lone surrogate is `BadSurrogate`; any other escape is `BadEscape`; an unescaped control character (< 0x20) is `UnexpectedChar`. Raw bytes must be valid UTF-8 (checked with `std/utf8.is_valid`); otherwise `BadUtf8`. The result string is valid UTF-8 and may contain U+0000 (from `\u0000`).
- A leading byte-order mark is not skipped: it is `UnexpectedChar` at offset 0.
- Nesting deeper than `max_depth` is `TooDeep` (the parser is recursive; the bound limits stack use to O(`max_depth`)). `max_depth == 0` is treated as 1.
- `parse` borrows `text` only for the call; the result does not alias it (strings are copied into the GC heap). Allocation: O(size of the input) in the GC heap; failure aborts like `gc.new` (`language.md` §11.4). Time: O(n). Never traps on malformed input (errors are values); traps only on allocation failure.
- `parse_str(s)` is `parse(s's bytes)`. Calls such as `json.parse(raw[..])` take a `Vec(u8)` through its slice (`AsSlice`, `language.md` §4.3, Q139; `std/vec` L-vec-4).

### 6.2 Printing

```
pub fn stringify(d: Dyn) -> String;                                                // anchor: compact
pub fn stringify_pretty(d: Dyn, indent: u32) -> String;                            // (new)
pub fn try_stringify(d: Dyn) -> Result(String, JsonErr);                           // (new)
pub fn write_into(d: Dyn, out: mut(String)) -> Result(void, JsonErr);              // (new) appends to out
```

- `stringify` is `try_stringify` that traps on error: `NotSerializable` (a `Fn` or `Host` value, or a non-finite `Float`, anywhere in the value) and `Cycle` (a list or map that contains itself on the current path) trap with a message naming the kind. Use `try_stringify` for data of unknown origin. `write_into` leaves `out` with the text produced before the error.
- Compact form: no whitespace, `,` and `:` as separators. `stringify_pretty` writes a newline and `indent` spaces per nesting level, `": "` after keys, no trailing newline; an empty list or map prints as `[]` / `{}`.
- Numbers: `Int` in decimal; `Float` with the digits of `std/fmt` (the shortest decimal string that parses back to the same `f64`, closest to the exact value, ties to the even digit; `fmt.md` Floats), with `.0` appended when it would otherwise look like an integer (so the tag round-trips). The result does not depend on the C locale. **Where the JSON spelling differs from `std/fmt`:** (1) a non-finite `Float` (`NaN`, `inf`, `-inf`) has no JSON form and is `NotSerializable`, where `fmt` prints `NaN`, `inf`, `-inf`; (2) fixed notation holds for `1e-6 <= |x| < 1e21` (the JavaScript range) and the exponent form (`1e21`, `1.5e-7`, `e` lowercase, no `+`, no leading zeros) is used outside it, where `fmt` switches at `1e-5` and `1e16`; (3) `-0.0` prints `-0.0` and parses back as `Float`, while the literal `-0` parses as `Int(0)`; (4) strings use the JSON escapes below, not the `Debug` escapes of `fmt`.
- Strings: `"` and `\` escaped; U+0008, U+000C, `\n`, `\r`, `\t` as `\b \f \n \r \t`; other bytes below 0x20 as `\u00XX`; `/` is not escaped; non-ASCII bytes are written as is. A `Str` whose bytes are not valid UTF-8 is written with each invalid sequence replaced by `\ufffd` (the rule of `utf8.chars`, `spec/memory.md` §4), so the output is always valid JSON text.
- Object members are written in the `DynMap` order (insertion order, Q175), so `stringify(parse(t))` is stable for the same `t`. Cycle detection keeps the set of lists/maps on the current path: O(depth) extra space.
- Allocation: the result `String` grows geometrically (`std/str`); traps on allocation failure. Time O(size of the value).
- The returned `String` is an owner (`std/str`); callers pass `s.as_bytes()` to `io.write_file` (`spec/examples/json_rpc.sc`).

### 6.3 Compile-time literal `json.lit`

```
pub comptime fn lit(text: str) -> expr;        // the declaration form is `comptime fn name(params) -> R { ... }`, grammar.md §2.3; called as `json.lit(...)` (Q141)
```

`lit` takes a compile-time constant string (`eval`, `language.md` §3.5), most conveniently a raw string (`json.lit(r#"{ "a": [1, 2] }"#)`, `language.md` §5), and parses the JSON text itself (`spec/dyn.md` §5), so it works in static files that have no `list`/`map` literals. An argument that is not a compile-time `str` is an error at the call. A later quote-argument form, `json.lit(quote { ... })`, is deferred (`language.md` Annex B). It expands, at the call site, to a block expression that builds the value with `Dyn.map()`, `Dyn.list()`, `Dyn.from(...)` and `Dyn.str_copy(...)` calls, in source order:

- an object becomes `Dyn.map()` followed by one `set` per member; an array `Dyn.list()` followed by one `push` per element;
- `null` is `Dyn.null()`, `true`/`false` and numbers use `Dyn.from(...)` (an integer literal that fits `i64` is `Int`, otherwise `Float`; the literal grammar is §6.1's). Compile-time code has no floats (`language.md` Q46), so a number that is not an `i64` integer is not converted by `lit`: the expansion passes its source text to the run-time constructor `Dyn.float_text(text)`, which converts it as `json.parse` does (Q196). `lit` is an ordinary `comptime fn` with a body written in SafeC, not an intrinsic, strings use `Dyn.str_copy` (a literal is not `str(static)` here because the expansion is one expression);
- the literal must be valid JSON (§6.1's grammar, no comments, no trailing commas); an error stops compilation at the offending token with E601 (`language.md` §15.2, "another compile-time call failed"), naming the position. Fuel and depth: E600 if the literal exhausts the compile-time fuel budget.
- The expansion contains no splice of caller names. A value that is only known at run time is assigned after construction: `var d = json.lit(r#"{ "n": 0 }"#); d["n"] = Dyn.from(n);` (build then assign; run-time interpolation into the literal is deferred, `language.md` Annex B).

### 6.4 Typed values: `derive_dyn` plus `parse`/`stringify` (Q177)

There is no `derive_json` and no typed `parse_as`/`stringify_as`: a struct or enum meets JSON by deriving its `Dyn` conversion in its own unit (`derive.md` §5.5) and composing it with this module, two lines each way:

```
derive.derive_dyn(Point);                                      // IntoDyn(Point) and FromDyn(Point), std/dyn

const text = json.stringify(IntoDyn.into_dyn(p));              // Point -> text
const back = FromDyn.from_dyn(json.parse(bytes)?)?;            // text -> Result(Point, DynErr)
```

The JSON shape is the `derive_dyn` encoding (a struct is an object keyed by field name, in declaration order; a payload-free variant a string; a variant with payload an object with a `"tag"` entry). A decoding failure is a `DynErr { kind, field }` of `std/dyn`, a parse failure a `JsonErr`; `?` in a function with another error type needs an `ErrFrom` satisfaction for each (the pattern of §10). `derive_dyn` traps on a `u64` field above `i64`'s maximum (`derive.md` §5.5), so untrusted `u64` values are converted explicitly before `into_dyn`.

## 7. Errors

- `JsonErr` and `JsonErrKind` (§3). `parse*`, `try_stringify`, `write_into` return them; `stringify` traps for the two print kinds.
- Diagnostics: E505 (a `json.parse` result used where `ErrFrom(E, JsonErr)` is missing at `?`), E601/E600 (a malformed or over-large `json` literal), E013 (`Dyn` results stored in untraced storage).
- Traps: allocation failure; `stringify` of a non-serialisable or cyclic value.

## 8. Safety

No `unsafe` in the public API. Internally the printer reads `Dyn` containers through their per-operation guards; the parser builds values through the public `Dyn` constructors, so no invariant of `std/dyn` is bypassed. Recursion depth is bounded by `max_depth` (parse) and by the cycle check plus a depth bound of 1024 (print); beyond it `stringify` traps with `Cycle`-class message `too deep`, `try_stringify` returns `Cycle`.

## 9. C lowering and platform

- Plain C99 functions in libsafec over the `ScDyn` representation. No `<stdio.h>`, no `strtod`/`snprintf` dependence on the current locale: SafeC programs run in the C locale unless foreign code calls `setlocale`, and the implementation must not read `LC_NUMERIC`; a conforming implementation may ship its own float scanner and printer.
- Needs the GC binding (results are GC-allocated). The `json.lit` expansion exists only at compile time and emits ordinary `Dyn` calls.
- Freestanding: needs allocator and GC (tier 2); no OS access.

## 10. Examples

```
use io   = include(std/io.sc);
use rw   = include(std/rw.sc);
use json = include(std/json.sc);
use text = include(std/str.sc);
include(std/dyn.sc);                               // Dyn unqualified, as used below

enum AppErr { Io(rw.IoErr), Json(json.JsonErr), Missing }
satisfy ErrFrom(AppErr, rw.IoErr)     { const from_err = (e: rw.IoErr) -> AppErr => AppErr.Io(e); }
satisfy ErrFrom(AppErr, json.JsonErr) { const from_err = (e: json.JsonErr) -> AppErr => AppErr.Json(e); }

fn port(path: str) -> i64 or AppErr {
    const raw = io.read_file(path)?;               // Result(Vec(u8), IoErr)
    const cfg = json.parse(raw[..])?;              // Result(Dyn, JsonErr)
    return cfg["port"].try_as_i64().ok_or(AppErr.Missing);
}

fn roundtrip(src: str) -> text.String {
    const d = json.parse_str(src) or else (e) { return text.String.new(); };
    return json.stringify(d);                       // compact, object order preserved
}

fn limits() -> Dyn {
    return json.lit(r#"{ "max": 10, "tags": ["a", "b"], "on": true }"#);   // raw string, no escapes (Q141)
}
```

## 11. Open questions

1. **L-json-1: call syntax of `comptime fn json`.** **Resolved (Q141):** the macro is `json.lit(...)` (no collision with the qualifier `json`), a `comptime fn` taking a compile-time constant string, written as a raw string (`json.lit(r#"{ "a": [1, 2] }"#)`); JSON errors are reported at the exact position, anything else is an error at the call; the quote-argument form and run-time interpolation are deferred to Annex B.
2. **L-json-2: failure mode of `stringify`.** **Resolved (group C):** `stringify` traps, `try_stringify` returns the error. The anchor gives `stringify(d: Dyn) -> String` (total). Dyn values containing `Fn`, `Host`, non-finite floats or cycles cannot be printed. Options: trap (this file, plus `try_stringify`); print `null` for non-serialisable leaves (silent data loss, JavaScript-like); make `stringify` return `Result` (changes the anchor).
3. **L-json-3: large integers and float precision.** **Resolved (group C):** `ParseOpts.int_overflow: IntOverflow { Float, Error }`, default `Float` (nearest `f64`); `Error` gives `BadNumber`. Integers outside `i64` become `Float` and lose precision (as in JavaScript). Option: add `BigInt` text preservation (rejected: no `Dyn` variant); or error `BadNumber` for out-of-range integers (stricter, loses valid inputs). Recommended: as specified.
4. **L-json-4: duplicate keys.** **Resolved (group C):** last value wins at the first position; `reject_duplicates` is not added in v1. RFC 8259 leaves behaviour open. Chosen: last value wins at the first position. Option: `ParseOpts.reject_duplicates`.
5. **L-json-5: map order.** Depends on L-dyn-1 and Q17. Without a decision on insertion order, `stringify` output order is unspecified and a round trip may reorder members. **Resolved (Q175):** `DynMap` is in insertion order, so `parse` keeps the member order of the text, `stringify` writes it back in that order, and a round trip does not reorder members (a duplicate key keeps its first position).
6. **L-json-6: `ParseOpts` growth.** **Resolved (group C):** only `max_depth` and `int_overflow` in v1; `max_bytes` is added later through the same `parse_with`. Only `max_depth` exists; limits on input size or string length (resource exhaustion by large inputs) are not specified. Recommended: add `max_bytes` later with the same `parse_with`.
