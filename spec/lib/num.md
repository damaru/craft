# std/num: integer methods, number parsing and float-to-integer conversion

Date: 2026-12-06
Status: Candidate (the prelude integer methods of 6.1 are anchored in `spec/language.md` §13.1, Q179; the rest of this file is the only specification and is a proposal until the user approves it)
Tier: 1 (no allocator; no binding; freestanding)
Anchor: `spec/language.md` §13.1 (integer methods, `Integer(T)`), §3.2 (folded `min_value`/`max_value`), §4.1 (wrapping arithmetic, Q72, Q83), §4.8 (`as`); `spec/generics.md` §4 (`Integer`); `spec/rules.md` G.4.0
Depends on: `std/error` (`Error`); prelude `Option`, `Result`, `Integer`
Replaces: `<stdlib.h>` (`atoi`, `atol`, `strtol`, `strtoul`, `strtod`, `strtof`, `abs`, `labs`), `<stdint.h>` limit macros (`INT_MAX`, `UINT64_MAX`, ...), GCC/Clang `__builtin_add_overflow`, `__builtin_clz`, `__builtin_popcount`, `__builtin_bswap32`

## 1. Purpose and scope

SafeC integer arithmetic wraps (`language.md` §4.1) and `as` between integer types wraps modulo 2ⁿ (Q83, §4.8), so a program that must detect overflow, saturate, or read a number from text needs library operations. This file specifies three things:

- the **integer methods** of the prelude (6.1): checked, saturating and wrapping arithmetic, absolute difference, square root, power, bit counting, rotation and byte order, `gcd`, the limits `min_value()` and `max_value()`, and the checked conversion `checked_from`; they are prelude methods on the primitive integer types (`language.md` §6.7, §13.1), not functions of this module, and are documented here because they are the library half of the same facility;
- **number parsing** (6.2, 6.3): `parse_int`, `parse_int_radix`, `parse_f64`, `parse_f32` and `ParseErr`, the shared home of what `atoi`/`strtol`/`strtod` do in C and of what `std/cli`'s argument parser needs (L-str-10);
- **float-to-integer conversion** that does not trap (6.4): `try_float_to_int`, `sat_float_to_int` (moved here from `std/math`, L-math-4).

Not here: number *formatting* (`std/fmt`); arbitrary-precision integers, rational and complex numbers (not in v1); a numeric requirement that lets generic code do arithmetic (`CheckedArith(T)`, open question C26, because a generic body may call only requirement operations, `spec/rules.md` H.5); locale-dependent parsing (none); hexadecimal float literals and `0x`/`0o`/`0b` prefixes in text (v1 parses plain decimal and an explicit radix, 6.2); whitespace trimming and `_` separators (the caller trims, `std/str` `trim_ascii`).

## 2. Import

```
use num = include(std/num.sc);
```

After the import: `num.parse_int`, `num.parse_int_radix`, `num.parse_i32`, `num.parse_i64`, `num.parse_u32`, `num.parse_u64`, `num.parse_usize`, `num.parse_f64`, `num.parse_f32`, `num.try_float_to_int`, `num.sat_float_to_int`, `num.ParseErr`, `num.ParseErrKind`. The integer methods of 6.1 need no import: they are prelude methods.

## 3. Types

```
pragma(non_exhaustive)
pub enum ParseErrKind { Empty, InvalidDigit, Overflow, Underflow }
pub struct ParseErr { pub kind: ParseErrKind, pub at: usize }
```

- `ParseErrKind` is declared `pragma(non_exhaustive)` (`language.md` §3.1, Q173): outside this unit a `match` on it needs a `default` arm (E322), and kinds are only appended (`lib/README.md` Conventions). `Empty`: the text has no digits (it is empty, or holds only a sign). `InvalidDigit`: a byte that cannot appear at its position (a non-digit, a digit not below the radix, a second sign, a `-` before an unsigned type, whitespace, `_`). `Overflow`: the value is above the type's maximum. `Underflow`: the value is below the type's minimum (negative integers only; floats never report either, see 6.3).
- `ParseErr` is a plain value type: `Copy`, `Zeroable` (zero is `Empty` at offset 0), `Send`, `Sync`, no `Drop`, not an owner, not GC-carrying; C layout is a struct of an `int`-sized tag and a `size_t`. `at` is a byte offset into the text: for `Empty` it is the length of the text; for `InvalidDigit` the offset of the first offending byte; for `Overflow` and `Underflow` the offset of the digit at which the value first left the range of the type.
- The floats and the integers themselves are primitives of the prelude.

## 4. Requirements

`Error(ParseErr)` is satisfied in this unit (`rules.md` H.3, place 2: the head type's unit); `message` returns a fixed `str(static)` per kind (`"empty number"`, `"invalid digit"`, `"number too large"`, `"number too small"`), accepted as `str(a)` (`spec/errors.md` §3). The module declares no requirement of its own; it uses the prelude `Integer(T)` (`generics.md` §4, Q179) to constrain the type arguments of `parse_int` and the float conversions.

## 5. Constants

None. The limits of an integer type are the folded prelude functions `T.min_value()` and `T.max_value()` (6.1), usable in constant positions (`language.md` §3.2, Q179); the float limits are in `std/math`.

## 6. Functions and methods

### 6.1 The prelude integer methods

For every integer type `T` (`i8`, `i16`, `i32`, `i64`, `isize`, `u8`, `u16`, `u32`, `u64`, `usize` and each `c_*` type, Q66), written in the prelude as intrinsic declarations (`language.md` §6.7, §13.1). Both `u32.checked_add(a, b)` and `a.checked_add(b)` are valid. `U` is the unsigned type of the same width as `T`; `bits` is the width of `T` (the target's for `usize`, `isize` and the `c_*` types). All are pure, never allocate, and are total except where a trap is stated; every trap names the method and the operands (Q160). Complexity is O(1) for all but `isqrt`, `pow`, `checked_pow` and `gcd` (O(bits), O(log e), O(log e), O(bits) respectively).

```
fn T.checked_add(self: T, b: T) -> Option(T);    // also checked_sub, checked_mul, checked_div, checked_rem
fn T.checked_neg(self: T) -> Option(T);
fn T.checked_shl(self: T, n: u32) -> Option(T);  // also checked_shr
fn T.saturating_add(self: T, b: T) -> T;         // also saturating_sub, _mul, _div, _rem
fn T.saturating_neg(self: T) -> T;
fn T.saturating_shl(self: T, n: u32) -> T;       // also saturating_shr
fn T.wrapping_add(self: T, b: T) -> T;           // also wrapping_sub, _mul, _div, _rem
fn T.wrapping_neg(self: T) -> T;
fn T.wrapping_shl(self: T, n: u32) -> T;         // also wrapping_shr

fn T.abs(self: T) -> T;                          // signed types only; traps for MIN
fn T.checked_abs(self: T) -> Option(T);          // signed types only; None for MIN
fn T.wrapping_abs(self: T) -> T;                 // signed types only; MIN for MIN
fn T.unsigned_abs(self: T) -> U;                 // signed types only; never traps
fn T.abs_diff(self: T, b: T) -> U;
fn T.isqrt(self: T) -> T;
fn T.pow(self: T, e: u32) -> T;
fn T.checked_pow(self: T, e: u32) -> Option(T);
fn T.gcd(self: T, b: T) -> T;                    // unsigned types only

fn T.count_ones(self: T) -> u32;
fn T.leading_zeros(self: T) -> u32;
fn T.trailing_zeros(self: T) -> u32;
fn T.rotate_left(self: T, n: u32) -> T;          // also rotate_right
fn T.swap_bytes(self: T) -> T;
fn T.to_le(self: T) -> T;                        // also to_be
fn T.from_le(x: T) -> T;                         // also from_be

fn T.min_value() -> T;
fn T.max_value() -> T;
fn T.checked_from(I: type, x: I) -> Option(T) where Integer(I);
```

- **Checked.** The result is `None` when the mathematical result does not fit `T`, for a zero divisor, for `MIN / -1` and `MIN % -1` of a signed type, and for a shift amount `n >= bits`. `checked_neg` is `None` for `MIN` of a signed type and for every non-zero unsigned value. Never traps.
- **Saturating.** The mathematical result clamped to `[min_value(), max_value()]`. `saturating_div` of `MIN / -1` is `MAX`; `saturating_rem` of `MIN % -1` is 0; a zero divisor traps (there is no value to saturate to). `saturating_neg` is `MAX` for the `MIN` of a signed type and 0 for an unsigned value. `saturating_shl` is the left shift when no significant bit is lost, otherwise `MAX` (or `MIN` for a negative value), and for `n >= bits` is 0 for a zero value and the clamp otherwise; `saturating_shr` never overflows and for `n >= bits` is 0 for non-negative values and -1 for negative ones (arithmetic shift).
- **Wrapping.** The result modulo 2ⁿ, the semantics of the operators (`language.md` §4.1). `wrapping_div` of `MIN / -1` is `MIN` and `wrapping_rem` of `MIN % -1` is 0 (the operators `/` and `%` trap there, §7.1); a zero divisor traps. `wrapping_shl` and `wrapping_shr` take `n mod bits` as the shift amount (the operators `<<` and `>>` trap for a count not below the width, Q35). `wrapping_shr` is arithmetic for signed types.
- **`abs`** is defined for the signed types and traps for `MIN` (the result does not fit; Q183, amends Q179). Where `MIN` can occur use **`checked_abs`** (`None` for `MIN`), **`wrapping_abs`** (`MIN` for `MIN`, the two's-complement result) or **`unsigned_abs`**, which returns the magnitude as `U` (`(-128i8).unsigned_abs()` is `128u8`) and never traps. **`abs_diff`** is `|self - b|` as `U`, never overflowing, `abs_diff` of two unsigned values is the larger minus the smaller. **`isqrt`** is the floor of the square root (`isqrt(15) == 3`) and traps for a negative value. **`pow(e)`** traps when the result does not fit; `0.pow(0)` is 1. **`checked_pow(e)`** returns `None` instead. **`gcd`** (unsigned types) is the greatest common divisor, `gcd(0, b) == b`, `gcd(0, 0) == 0`.
- **Bits.** `count_ones` is the population count, `leading_zeros` and `trailing_zeros` count from the most and least significant end (both return `bits` for 0). `rotate_left(n)` and `rotate_right(n)` rotate by `n mod bits`. `swap_bytes` reverses the byte order (the identity for the 8-bit types). `to_le`/`from_le` convert between the native and the little-endian byte representation (the identity on a little-endian target, `swap_bytes` on a big-endian one); `to_be`/`from_be` the converse. The value type stays `T`: they permute bytes inside an integer and do not produce a byte array (`std/encoding` writes bytes).
- **`min_value()` and `max_value()`** are pure intrinsics the compiler folds (`language.md` §3.2, Q179). They are compile-time constants, valid in a top-level `const`, an array length, a `when` condition and a type argument, and are not patterns (use a guard or an `if`).
- **`checked_from(I, x)`** is `Some(v)` when `x`, read as a mathematical integer, is representable in `T`, else `None`: the checked form of `x as T`, which wraps (Q83). It is the conversion `derive_dyn` uses for `u64` and `usize` fields (`derive.md` §5.5).
- No `overflowing_*` family and no `i128`-style widening multiply in v1 (the decision made `overflowing_*` optional; none is provided).

Examples: `200u8.checked_add(100)` is `None`, `200u8.saturating_add(100)` is 255, `200u8.wrapping_add(100)` is 44; `(-128i8).checked_neg()` is `None`; `u32.max_value()` is 4294967295; `i64.checked_from(u64, 1 << 63)` is `None`.

### 6.2 Integer parsing

```
pub fn parse_int(T: type, s: str) -> Result(T, ParseErr) where Integer(T);
pub fn parse_int_radix(T: type, s: str, radix: u32) -> Result(T, ParseErr) where Integer(T) requires(2 <= radix && radix <= 36);
pub fn parse_i32(s: str) -> Result(i32, ParseErr);       // also parse_i64, parse_u32, parse_u64, parse_usize
```

- **Grammar** (v1, normative): an optional sign, then one or more digits, then the end of the text. The sign `+` is accepted for every type; `-` is accepted only for a signed type (for an unsigned type it is `InvalidDigit` at offset 0, including `-0`). The digits are `0-9` for `parse_int` (radix 10) and `0-9`, `a-z`, `A-Z` below the radix for `parse_int_radix` (letters of either case). **No** whitespace (leading, trailing or inside), **no** `_` separators, **no** `0x`/`0o`/`0b` prefix, **no** locale: a caller that wants prefixes strips them and passes the radix (`std/cli` does this). An empty text, or a sign with no digit, is `Empty`.
- **Range.** The value must fit `T`: above `T.max_value()` is `Overflow`, below `T.min_value()` is `Underflow` (so `parse_int(i8, "-129")` is `Underflow` and `parse_int(u8, "256")` is `Overflow`); leading zeros are allowed and do not count. The whole text is checked: the error offset is where the value left the range (6.1 `at`), never a partial result.
- `parse_int_radix` with a `radix` outside 2 to 36 traps (a contract, checked at run time, `language.md` §9.9). `parse_i32` and the four like it are `parse_int` at one fixed type.
- Total: no trap on any bytes of `s` (a non-UTF-8 `str` is `InvalidDigit` at the first byte above 0x7F). Pure, O(len), does not allocate. The implementation accumulates in the unsigned type of the same width with checked multiply-add, and is the one place `Integer(T)` is more than a marker: `std/num` is a compiler-provided unit, and `parse_int` is an intrinsic bound to libsafec C per width (`sc_num_parse_*`, 9).

### 6.3 Float parsing

```
pub fn parse_f64(s: str) -> Result(f64, ParseErr);
pub fn parse_f32(s: str) -> Result(f32, ParseErr);
```

- **Grammar:** an optional sign (`+` or `-`), then either (a) the decimal form: digits with an optional `.` (at least one digit in the integer or the fraction part, so `1.`, `.5` and `5` are valid and `.` is not), then an optional exponent, `e` or `E`, an optional sign and one or more digits; or (b) `inf`, `infinity` or `nan` in any case (`Inf`, `NAN`, `-Infinity`). Nothing else: no hexadecimal floats, no `_`, no whitespace, no locale (the decimal separator is always `.`). A NaN has the sign bit of its sign and an unspecified payload (`language.md` §4.1).
- **Correct rounding.** The result is the exact decimal value rounded to the nearest representable value of the target type, ties to even, independent of the platform, the C locale and the floating-point environment: a text that is exactly halfway between two neighbours rounds to the one with the even significand. `parse_f32` rounds once from the decimal text, not through `f64` (no double rounding). The algorithm is Eisel-Lemire for the fast path with a **bounded** big-decimal fallback for the cases it cannot decide; the fallback uses a fixed work area on the stack (a decimal significand truncated to the 800 significant digits that suffice to decide any `f64` rounding, with a sticky flag for any further non-zero digit), so there is **no allocation**, and the work is O(len) for the scan plus a bounded constant.
- **Range (group C, normative).** Overflow returns the infinity of the sign: a value too large for the type (that is, one that rounds to beyond the largest finite value) is `+inf` or `-inf`. Underflow is gradual: a value below the normal range is correctly rounded to a subnormal, or to a zero of its sign when it is below half the smallest subnormal, as IEEE 754 prescribes (round to nearest, ties to even, from the exact decimal value). The zero text keeps its sign: `-0` and `-0.0` parse to `-0.0`, `0` to `+0.0`. Neither overflow nor underflow is an error, so `Overflow` and `Underflow` are never returned for a float. Only `Empty` (no digits and no `inf`/`nan` word) and `InvalidDigit` (at the offending byte) occur. A very long digit string or exponent is handled (the exponent saturates, the digits beyond the work area set the sticky flag).
- **Round trip (cross-module property).** `std/fmt` prints floats as the shortest digit string that reads back to the same value (`fmt.md`, Display and Debug), so for every non-NaN `x`, `parse_f64(format(x)) == Ok(x)` (bitwise, `-0.0` included), and the same for `f32`. It is checked by the conformance tests of `libsafec` over all the interesting bit patterns and a random sample (the same checker as the `sample(n)` generator, `rules.md` B.2); it is not a SafeC `law`, because a law may not mention a float (`rules.md` C.5; floats are excluded from `by test`, B6/Q172). The B16 round-trip "law" `parse_f64(format(x)) == x` is therefore not a law: it is a documented guarantee checked by the conformance suite.

### 6.4 Float to integer

```
pub fn try_float_to_int(T: type, x: f64) -> Option(T) where Integer(T);
pub fn sat_float_to_int(T: type, x: f64) -> T where Integer(T);
```

(Moved from `std/math`, where the four `try_to_i32`, `try_to_i64`, `try_to_u32`, `try_to_u64` were; they are now the instances of the generic form.) `x` is truncated toward zero. `try_float_to_int` is `None` for NaN, an infinity, and a truncated value outside `[T.min_value(), T.max_value()]` (`-0.9` truncates to 0 and gives `Some(0)`); it is the checked form of `x as T`, which traps (`language.md` §4.8). `sat_float_to_int` returns the nearest representable value: NaN gives 0, `+inf` and every value above the range give `T.max_value()`, `-inf` and every value below it `T.min_value()`. An `f32` argument is widened with `as f64` first (exact). Both are total, pure, never trap, never allocate.

## 7. Errors

`ParseErr` (3) satisfies `Error`. Traps (documented in 6.1 and 6.2): division or remainder by zero in `wrapping_div`, `wrapping_rem`, `saturating_div`, `saturating_rem`; `abs(MIN)`; `isqrt` of a negative value; `pow` overflow; `parse_int_radix` with a radix outside 2 to 36. Diagnostics from misuse (`language.md` §15.2): E505 (`parse_int`, `checked_from` or a float conversion with a type that is not an integer type: `bool`, `char`, a float or an enum has no `Integer` satisfaction; a user `satisfy Integer` is an error, `rules.md` G.4.0), E322 (a `match` on `ParseErrKind` without a `default` arm outside this unit), E114 (a call such as `u32.max_value()` written as a `match` pattern), E313 (a literal out of range for its type).

## 8. Safety

All functions are safe; there is no `unsafe` surface and no `unsafe satisfy`. The intrinsics are implemented by the compiler or libsafec C that uses the unsigned arithmetic of C99 (so signed overflow is never undefined behaviour, `language.md` §14.2). No `law` is stated; the facts of 6.1 and 6.3 are checked by the library's conformance tests, and the folded `min_value()`/`max_value()` take part in proofs as constants (`rules.md` C.3).

## 9. C lowering and platform

- The checked and saturating methods lower to inline C99 over the unsigned counterparts (or to `__builtin_*_overflow` where the toolchain has it, with the same results); `wrapping_*` to the unsigned C operation and a cast; `count_ones`, `leading_zeros`, `trailing_zeros` and `swap_bytes` to the toolchain builtins when available and to portable C99 loops or shifts otherwise; `isqrt`, `pow`, `gcd` to small libsafec routines (`sc_num_*`). `min_value()` and `max_value()` fold to the C limit constants (`INT32_MAX` and so on, never a computed value) and so are usable in `static const` initialisers, array lengths and `switch` labels of the generated C.
- Parsing: `parse_int` instantiated at `T` calls `sc_num_parse_<T>` (one per width and signedness); `parse_f64` and `parse_f32` call `sc_num_parse_f64`/`sc_num_parse_f32`, portable C99 with no `strtod` and no locale: the result does not depend on the C library, which is what makes it identical on every target and keeps the module Tier 1. The routines use no global state and no `errno`.
- Freestanding: everything works; there is no allocation and no OS call.

## 10. Examples

```
use num = include(std/num.sc);

const MAX_PORT: u32 = u16.max_value() as u32;          // folded intrinsic in a top-level const
var table: [u8.max_value() as usize + 1]u32;           // array length

fn port(text: str) -> u16 or num.ParseErr {
    const n = num.parse_u32(text)?;
    return u16.checked_from(u32, n) or num.ParseErr { kind: num.ParseErrKind.Overflow, at: 0 };
}

fn scaled(x: i32, k: i32) -> i32 {
    return x.saturating_mul(k);                          // clamps instead of wrapping
}

fn distance(a: i32, b: i32) -> u32 {
    return a.abs_diff(b);                                // u32, never overflows (i32.min_value() to i32.max_value() fits)
}

fn read_rate(s: str) -> f64 {
    return num.parse_f64(s) or 0.0;                      // "1e-3", "0.1", "inf" and "NaN" all parse
}
```

## 11. Open questions

- **L-num-1: a numeric requirement.** **Deferred (group C):** numeric requirements such as `CheckedArith(T)` (C26). The prelude `Integer(T)` has no operations, so generic numeric code cannot be written (`rules.md` H.5). A `CheckedArith(T)` requirement over the integer types, with `checked_add` and the rest as operations, would let `sum(T, xs) where CheckedArith(T)` exist. Deferred to group C (C26); the methods of 6.1 are the same names, so the requirement can be added without renaming.
- **L-num-2: prefixed and separated literals.** **Resolved (group C):** `parse_int` takes no `0x`/`0o`/`0b` prefixes or `_`; a `parse_literal` only if a use appears. `0x`, `0o`, `0b` prefixes and `_` separators are not parsed by `parse_int` (v1). Options: a `parse_literal` for SafeC literal syntax; or a `ParseOpts`. Recommendation: add `parse_literal` if a use appears; `std/cli` strips prefixes itself.
- **L-num-3: `overflowing_*`.** **Resolved (group C):** not provided. Not provided (optional in the decision). `(T, bool)` results are expressible as `wrapping_*` plus `checked_*`.
- **L-num-4: hexadecimal floats.** **Resolved (group C):** not parsed. Not parsed. `to_bits`/`from_bits` of `std/math` cover exact values.
