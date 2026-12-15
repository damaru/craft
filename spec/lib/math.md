# std/math: floating-point functions, constants and ordering helpers

Date: 2026-12-05
Status: Candidate (proposal; this file is the only specification)
Tier: 1 (freestanding; the transcendental functions use the math binding, by default the bundled CORE-MATH (Q187), see C lowering and `spec/bindings.md` §5, Q172)
Anchor: none (float semantics are anchored in `spec/language.md` §4.1 (Q72), §4.8, §7.1 and `spec/generics.md` §4 (Q94, Q136))
Depends on: none
Replaces: `<math.h>`, `<float.h>`, `<fenv.h>` (as unused: no environment access), the `errno` reporting of `<math.h>`

## Purpose and scope

`std/math` gives SafeC programs the C99 mathematical functions with the language's own float rules: IEEE 754 binary32 and binary64, round to nearest ties to even, no floating-point environment, no exception flags, no traps, and no `errno`. A domain or range error is an ordinary IEEE result (NaN, an infinity, a zero or a subnormal), exactly as `spec/language.md` §4.1 already makes `1.0 / 0.0` an infinity.

The module also provides the generic ordered `min`, `max` and `clamp`, and float classification and bit access.

Not here (Q179): integer arithmetic with overflow control, `abs_diff`, `isqrt`, `gcd`, bit counting and the limits `min_value()`/`max_value()` (prelude integer methods, `spec/language.md` §13.1, specified in `std/num` 6.1), number parsing, and the float-to-integer conversions `try_float_to_int` and `sat_float_to_int` (all `std/num`, `num.md`; the former `try_to_i32` family of this module moved there). Also not here: big numbers, complex numbers, random numbers (`std/rand`), `printf`-style output of floats (`std/fmt`), the float environment (`fenv`: deliberately absent, `spec/language.md` §4.1), the prelude float methods `f64.max`, `f64.min`, `f64.total_lt` and their `f32` forms (prelude, `spec/generics.md` §4; they remain the method forms and this module does not redeclare them).

## Import

```
use math = include(std/math.sc);
```

Names are reached qualified: `math.sqrt(x)`, `math.PI`. `f32` versions carry the suffix `f` in the C tradition (`math.sqrtf`), because SafeC has no overloading and a primitive type takes methods only in the prelude (`spec/language.md` §6.7). The module never declares `trap`, `unreachable` or any prelude name.

## Types

```
pub enum FloatClass { Nan, Infinite, Zero, Subnormal, Normal }
```

A plain enum: `Copy`, `Zeroable` (zero is `Nan`), `Send`, `Sync`, not an owner; it also receives the compiler-provided `PartialEq` and `Eq` (`spec/generics.md` §4). No other types. The floats themselves are the primitives `f32` and `f64`.

## Constants

All are `pub const` float constant expressions folded at compile time with the semantics of `spec/language.md` §3.2 (Q119); they are not available to `comptime fn` code, `when`, array lengths or propositions (E603).

| Name | Type | Value |
|---|---|---|
| `PI`, `TAU`, `E` | `f64` | 3.141592653589793, 2π, 2.718281828459045 |
| `FRAC_PI_2`, `FRAC_PI_4`, `FRAC_1_PI` | `f64` | π/2, π/4, 1/π |
| `SQRT_2`, `LN_2`, `LN_10`, `LOG2_E`, `LOG10_E` | `f64` | √2, ln 2, ln 10, log₂e, log₁₀e (correctly rounded to `f64`) |
| `INFINITY`, `NEG_INFINITY`, `NAN` | `f64` | `1.0 / 0.0`, `-1.0 / 0.0`, `0.0 / 0.0` (`NAN` is the positive canonical quiet NaN, Q161; the sign and payload of a NaN produced at run time are unspecified, §4.1) |
| `F64_MAX`, `F64_MIN_POSITIVE`, `F64_MIN_SUBNORMAL`, `F64_EPSILON` | `f64` | 1.7976931348623157e308, 2.2250738585072014e-308, 5e-324, 2.220446049250313e-16 (2⁻⁵²) |
| `PI_F32`, `TAU_F32`, `E_F32` | `f32` | the `f32` roundings of the above |
| `INFINITY_F32`, `NEG_INFINITY_F32`, `NAN_F32` | `f32` | likewise |
| `F32_MAX`, `F32_MIN_POSITIVE`, `F32_MIN_SUBNORMAL`, `F32_EPSILON` | `f32` | 3.4028235e38, 1.1754944e-38, 1e-45, 1.1920929e-7 (2⁻²³) |

`NAN` is not equal to itself (`NAN != NAN`, `spec/language.md` §7.1); test with `is_nan`.

## Requirements

None declared and none satisfied. Floats have no `Ord`, `Eq` or `Hash` (`spec/generics.md` §4, Q94), so the generic `min`, `max` and `clamp` reject them (E505) and the float functions `fmin`, `fmax`, `fclamp` are provided instead. A generic `Float(T)` requirement over `f32`/`f64` is deferred (L-math-1).

## Functions

Signatures are for `f64`. Each function of the groups *classification*, *sign*, *rounding*, *remainder*, *powers*, *trigonometry* and *scaling* has an `f32` twin whose name is the `f64` name followed by `f` (`sqrtf`, `sin_cosf`, `fmaxf`, `to_bitsf`, ...) and whose signature is the same with `f32` for `f64`, `u32` for `u64` (bits) and `i32` for exponents. All functions are total, pure, do not allocate, never trap (except the two stated contract traps), never raise a signal, and never read or write `errno` or the floating-point environment. They cannot be used in `requires`/`ensures` clauses: their implementations call foreign code, which is not contract-pure (E513, `spec/rules.md` B.4).

### Classification and bits

```
pub fn is_nan(x: f64) -> bool
pub fn is_inf(x: f64) -> bool
pub fn is_finite(x: f64) -> bool
pub fn is_normal(x: f64) -> bool
pub fn is_sign_negative(x: f64) -> bool
pub fn classify(x: f64) -> FloatClass
pub fn to_bits(x: f64) -> u64
pub fn from_bits(b: u64) -> f64
```

`is_nan` is `x != x`. `is_inf` is true for both infinities. `is_finite` is true for zero, subnormals and normals. `is_normal` excludes zero and subnormals. `is_sign_negative` reads the sign bit (true for `-0.0` and for NaNs with the bit set). `to_bits` and `from_bits` are the exact IEEE 754 binary64 bit pattern as `u64` (no conversion, no canonicalisation: every `u64` is a valid `from_bits` input, NaN payloads are preserved by the pair). O(1).

### Sign and extremes

```
pub fn abs(x: f64) -> f64
pub fn copysign(x: f64, y: f64) -> f64
pub fn signum(x: f64) -> f64
pub fn fmin(x: f64, y: f64) -> f64
pub fn fmax(x: f64, y: f64) -> f64
pub fn fclamp(x: f64, lo: f64, hi: f64) -> f64 requires(lo <= hi)
```

All exact. `abs(x)` clears the sign bit (so `abs(-0.0)` is `+0.0` and NaN stays NaN). `copysign` returns the magnitude of `x` with the sign bit of `y`. `signum` returns `1.0` or `-1.0` by the sign bit (so `signum(-0.0)` is `-1.0`), and NaN for NaN. `fmin` and `fmax` follow IEEE 754-2019 `minimumNumber`/`maximumNumber` (`spec/generics.md` §4, Q136, Q183): a NaN operand is ignored, NaN is returned only when both are NaN; `fmax(-0.0, +0.0)` is `+0.0` and `fmin(-0.0, +0.0)` is `-0.0` in either argument order (the prelude `f64.max` and `f64.min` agree, Q183; L-math-3). `fclamp(x, lo, hi)` is `fmin(fmax(x, lo), hi)`; a NaN `x` gives NaN; **traps** when `lo <= hi` is false, which includes a NaN bound (a run-time `requires` check unless the judgment of `spec/rules.md` C.3a discharges it).

### Generic ordered helpers

```
pub fn min(T: type, a: T, b: T) -> T where Ord(T)
pub fn max(T: type, a: T, b: T) -> T where Ord(T)
pub fn clamp(T: type, x: T, lo: T, hi: T) -> T where Ord(T) requires(!(hi < lo))
```

`min` is `a` unless `b < a`, then `b`; `max` is `b` if `a < b`, else `a`; so on a tie both return the first argument (deterministic for types with distinguishable equal values). `clamp` is `min(max(x, lo), hi)`; **traps** when `hi < lo`. The other value or values are dropped as for any moved argument. These cover every integer type, `usize`, `isize`, the `c_*` types and `char`; floats are rejected with E505 and use `fmin`/`fmax`/`fclamp`. O(1) comparisons.

### Rounding (all exact)

```
pub fn floor(x: f64) -> f64
pub fn ceil(x: f64) -> f64
pub fn trunc(x: f64) -> f64
pub fn round(x: f64) -> f64
pub fn round_even(x: f64) -> f64
pub fn fract(x: f64) -> f64
pub fn modf(x: f64) -> (f64, f64)
```

Each returns the mathematically exact integer (or fraction) result, so no rounding error is introduced; the sign of a zero result follows the input (`ceil(-0.5)` is `-0.0`, `round(-0.2)` is `-0.0`), and NaN, infinities and zeros map to themselves. `round` rounds halfway cases away from zero, `round_even` to the even neighbour (the IEEE rounding of ties to even). `fract(x)` is `x - trunc(x)`, exact. `modf(x)` returns `(fraction, integer_part)`, both with the sign of `x`; `modf(±inf)` is `(±0.0, ±inf)` and `modf(NaN)` is `(NaN, NaN)`.

### Remainder, scaling and fused operations

```
pub fn fmod(x: f64, y: f64) -> f64
pub fn fma(x: f64, y: f64, z: f64) -> f64
pub fn ldexp(x: f64, e: i32) -> f64
pub fn frexp(x: f64) -> (f64, i32)
```

- `fmod(x, y)`: the exact remainder of `x / y` truncated toward zero, with the sign of `x`; `fmod(±inf, y)`, `fmod(x, ±0)` and any NaN operand give NaN; `fmod(x, ±inf)` is `x`. Exact (no rounding error).
- `fma(x, y, z)`: `x * y + z` with a single rounding (the one rounding of §4.1, not two). Required to be correctly rounded; an implementation whose C library `fma` is not (some soft-float targets) must use the libsafec portable one (C lowering).
- `ldexp(x, e)`: `x * 2^e` with one rounding (exact unless the result is subnormal or overflows to infinity).
- `frexp(x)`: `(m, e)` with `x == m * 2^e` and `0.5 <= |m| < 1` for finite non-zero `x`; for zero, infinities and NaN, `(x, 0)` (the C99 exponent is unspecified there; this module fixes it to 0).

### Powers, roots, exponentials and logarithms

```
pub fn sqrt(x: f64) -> f64
pub fn cbrt(x: f64) -> f64
pub fn hypot(x: f64, y: f64) -> f64
pub fn pow(x: f64, y: f64) -> f64
pub fn powi(x: f64, n: i32) -> f64
pub fn exp(x: f64) -> f64
pub fn exp2(x: f64) -> f64
pub fn expm1(x: f64) -> f64
pub fn log(x: f64) -> f64
pub fn log2(x: f64) -> f64
pub fn log10(x: f64) -> f64
pub fn log1p(x: f64) -> f64
```

- `sqrt` is correctly rounded (IEEE 754): `sqrt(-0.0)` is `-0.0`, `sqrt(x)` for `x < 0` and `sqrt(NaN)` are NaN, `sqrt(+inf)` is `+inf`.
- `log` is the natural logarithm (C `log`); `log(0)` and `log(-0)` are `-inf`, `log(x < 0)` is NaN, `log(+inf)` is `+inf`; `log1p(x)` is `log(1 + x)` accurate near 0 (`log1p(-1)` is `-inf`, below `-1` NaN); `expm1(x)` is `exp(x) - 1` accurate near 0. `exp(-inf)` is `0.0`, `exp(+inf)` is `+inf`, overflow gives `+inf`, underflow gives `0.0` or a subnormal.
- `pow(x, y)` follows C99 Annex F.9.4.4: `pow(x, ±0)` is `1` for every `x` including NaN; `pow(1, y)` is `1` for every `y` including NaN; `pow(-1, ±inf)` is `1`; a negative finite `x` with a non-integer finite `y` gives NaN; `pow(±0, y)` for `y < 0` is `±inf` for an odd integer `y` (sign of the zero) and `+inf` otherwise. `powi(x, n)` is defined as `pow(x, n as f64)`.
- `hypot(x, y)` is `sqrt(x*x + y*y)` without undue overflow or underflow; `hypot(±inf, y)` is `+inf` even when `y` is NaN.
- `cbrt` is the real cube root and keeps the sign (`cbrt(-8.0)` is `-2.0`).

### Trigonometric and hyperbolic functions

```
pub fn sin(x: f64) -> f64
pub fn cos(x: f64) -> f64
pub fn tan(x: f64) -> f64
pub fn asin(x: f64) -> f64
pub fn acos(x: f64) -> f64
pub fn atan(x: f64) -> f64
pub fn atan2(y: f64, x: f64) -> f64
pub fn sinh(x: f64) -> f64
pub fn cosh(x: f64) -> f64
pub fn tanh(x: f64) -> f64
pub fn asinh(x: f64) -> f64
pub fn acosh(x: f64) -> f64
pub fn atanh(x: f64) -> f64
pub fn sin_cos(x: f64) -> (f64, f64)
pub fn to_radians(deg: f64) -> f64
pub fn to_degrees(rad: f64) -> f64
```

Angles are in radians. `sin`, `cos`, `tan` of an infinity or NaN are NaN. `asin` and `acos` of an argument outside `[-1, 1]`, `acosh` below 1 and `atanh` outside `[-1, 1]` are NaN (`atanh(±1)` is `±inf`). `atan2(y, x)` is the principal angle in `[-π, π]` of the point `(x, y)` and uses the signs of both zeros (`atan2(±0, -0)` is `±π`, `atan2(±0, +0)` is `±0`). `sin_cos(x)` is `(sin(x), cos(x))`. `to_radians(d)` is `d * (PI / 180.0)` and `to_degrees(r)` is `r * (180.0 / PI)`, each with the constant rounded once to `f64`.

### Conversion to integers

Moved to `std/num` (Q179, L-math-4): `num.try_float_to_int(T, x)` is the checked form of `x as T` (it replaces `try_to_i32`, `try_to_i64`, `try_to_u32`, `try_to_u64`) and `num.sat_float_to_int(T, x)` the saturating one (`num.md` 6.4).

### Reductions (Q203)

```
pub fn sum(s: slice(f64)) -> f64
pub fn sum_ordered(s: slice(f64)) -> f64
pub fn dot(a: slice(f64), b: slice(f64)) -> f64
pub fn norm2(s: slice(f64)) -> f64
```

The order of evaluation is part of the specification (`spec/language.md` §4.1, Q203). `sum`, `dot` and `norm2` keep 8 accumulators, element `i` going to accumulator `i % 8`, and combine them by a fixed balanced tree `((a0+a1)+(a2+a3))+((a4+a5)+(a6+a7))`; `norm2` is the square root of that sum of squares. The result is bit-identical on every target and vectorisable under the strict floating-point rules. `sum_ordered` is the left fold. `dot` traps when the lengths differ. The `f32` forms compute in `f32`.

## Accuracy and reproducibility

- **Exact or correctly rounded** (same bits on every conforming target): the classification and bit functions, `abs`, `copysign`, `signum`, `fmin`, `fmax`, `fclamp`, all rounding functions, `fmod`, `fma`, `ldexp`, `frexp`, `modf`, `sqrt`, `to_radians`, `to_degrees` and the constants.
- **Accuracy of the transcendental functions (Q172)**: `cbrt`, `hypot`, `pow`, `exp*`, `log*`, and all trigonometric and hyperbolic functions return a value within a few units in the last place of the exact result. With the default **`core-math` math binding** (`--math-binding=core-math`, `spec/bindings.md` §5, Q187) the results are those of the bundled CORE-MATH C99 code, which are correctly rounded (in `f32` as well as `f64`) and identical on every target, so they are reproducible; with `--math-binding=system` they are the platform libm's, may differ between targets and library versions, and are outside the cross-target reproducibility of design rule 5. The binding is part of the configuration hash and the build report names it (L-math-2).
- **Caveats (Q172).** (1) Reproducibility of the CORE-MATH results relies on the float policy of `spec/language.md` §4.1 (Q72): `FP_CONTRACT OFF`, `FLT_EVAL_METHOD == 0` and the driver flags of `spec/modules-and-tooling.md` §5, which are already pinned; a build that cannot meet them is not reproducible and says so in the report. (2) Laws never depend on reproducibility: floats are excluded from `by test` and from proofs (`spec/rules.md`), so no law or proof mentions the value of a transcendental function. (3) The exact operations (`sqrt`, `fabs`/`abs`, `floor`, `ceil`, `trunc`, `fmin`/`fmax`, `copysign`, classification, `fma`, `round_even`) are the same under both bindings; only the transcendental group differs. (4) Math is never E214: the `core-math` binding is plain C99 inside libsafec and needs no target capability.
- Evaluation is as `spec/language.md` §4.1: each call is one IEEE operation in its operand type, with `FP_CONTRACT` off and `FLT_EVAL_METHOD` 0; the `f32` functions compute in `f32`, not in `f64` followed by a rounding.

## Errors

None: no `Result`, no error type, no `errno` (SafeC does not expose `errno` at all; `std/error` maps C `errno` only at foreign boundaries). Contract traps: `fclamp` and `clamp` when the bounds are reversed (or, for `fclamp`, a NaN). Diagnostics raised by misuse: E505 (a float, or any type without `Ord`, passed to `min`/`max`/`clamp`), E603 (a float constant used where compile-time evaluation is required), E513 (a function of this module used in a contract), E300 (an `f32` where `f64` is expected: there is no implicit conversion; write `x as f64` or the `f` twin).

## Safety

All functions are safe. Internally: `to_bits`/`from_bits` read an untagged `union` field in `unsafe` (every bit pattern of the integer is a valid float and the reverse, `spec/language.md` §14.2 invariant-values row); calls to libm are `unsafe` foreign calls on pure functions. The module relies on SafeC code never changing the floating-point environment (§4.1): a foreign function that left a non-default rounding mode would make results undefined (unsafe code's obligation). No `unsafe satisfy`.

## C lowering and platform

- Exact operations: portable C99 in libsafec (`sc_math_*`) built from integer bit manipulation and `<float.h>`-free algorithms where C99 does not guarantee the property (`fma` and `round_even` are not taken from a library that may implement them inexactly; `floor`/`ceil`/`trunc` have exact C library implementations that may be used when the build asserts it).
- Transcendental functions and `cbrt`, `hypot`, `pow` (Q172): lowered to calls of the `sc_math_*` functions (`sc_math_sin`, `sc_math_sinf`, ...) of the **math binding** selected by `--math-binding=core-math|system` (default `core-math`; `spec/bindings.md` §5, Q187). `core-math` is libsafec's bundled, plain C99 CORE-MATH code (one function per object file, so only the used ones are linked); under `system` each `sc_math_*` is a thin forwarder to the platform's `<math.h>` function of the same name (`sin`, `sinf`, ...), so the generated code is the same under both. The compiler builds with `errno` ignored; whether the C library also sets `errno` is not observable from SafeC. `math_errhandling` and `FENV_ACCESS` are not used.
- Freestanding targets: with the default `core-math` binding every function works and needs no libm. With `--math-binding=system` on a toolchain without a libm, each transcendental function reports a link error (E406, an undefined `sin`).
- Constants lower to C `double`/`float` constants written as exact hexadecimal float literals (C99 `0x1.921fb54442d18p+1`), so the C compiler's decimal parsing cannot change them.

## Examples

```
use math = include(std/math.sc);
use num  = include(std/num.sc);

fn hypot_unit(x: f64) -> f64 {
    const angle = math.to_radians(x);
    const (s, c) = math.sin_cos(angle);
    return math.sqrt(s * s + c * c);              // 1.0 up to rounding
}

fn percent(v: f64) -> u32 {
    const c = math.fclamp(math.round(v * 100.0), 0.0, 100.0);
    return num.try_float_to_int(u32, c) or 0;
}

fn main() -> i32 {
    const n = math.min(7, 3);                     // generic, i32
    const m = math.fmax(math.NAN, 2.0);           // 2.0: a NaN operand is ignored
    const ok = math.is_nan(math.log(-1.0));       // true: a domain error is NaN, no errno
    return n + (percent(0.42) as i32) + (if ok { 1 } else { 0 }) + (m as i32);
}
```

## Open questions

- **L-math-1.** `f32`/`f64` naming. The `f`-suffix twins duplicate every signature. Alternative: a `Float(T)` requirement satisfied by `f32` and `f64` in this module (a user requirement may be satisfied for primitives in its own unit, `spec/language.md` §9.9) with generic `sqrt(T: type, x: T) -> T where Float(T)`. That costs a large requirement and a dispatch layer per function. Recommendation: suffix twins in v1; revisit with `std/num`. **Resolved (Q179):** the `f`-suffix twins stay in v1; a generic numeric requirement is group C item C26.
- **L-math-2.** Cross-target reproducibility of transcendental functions. Binding to the target libm is portable but not bit-reproducible (design rule 5 and the `sample(n)` reproducibility story of `spec/rules.md` B.2 speak for it). Options: (a) libm only; (b) libsafec ships a portable implementation (fdlibm-derived under Q172, CORE-MATH since Q187), used by default and replaceable by libm with a flag. Recommendation: (b), so `std/math` is genuinely Tier 1 and deterministic. **Resolved (Q172):** (b): the default is the bundled CORE-MATH (`--math-binding=core-math`, Q187; it was fdlibm under Q172), `--math-binding=system` selects the platform libm, the choice is recorded in the configuration hash, and math is never E214 (`spec/bindings.md` §5).
- **L-math-3.** Signed-zero ties for `fmin`/`fmax`: this module defines them; the prelude `f64.max`/`f64.min` (`spec/generics.md` §4) leave them unspecified. Recommendation: make the prelude agree (`max(-0.0, +0.0) = +0.0`). **Resolved (Q183):** the prelude `f32`/`f64` `max`/`min` follow IEEE 754-2019 `maximumNumber`/`minimumNumber`, so they agree with `fmax`/`fmin` (NaN ignored, `-0 < +0`).
- **L-math-4.** `f32 -> f64` mixed forms and float-to-integer saturating conversions. **Resolved (Q179):** `std/num` has `try_float_to_int` and `sat_float_to_int` (`num.md` 6.4), which replace this module's `try_to_*`; there are no mixed `f32`/`f64` forms (widen with `as f64`).
- **L-math-5.** Home of integer helpers. **Resolved (Q179):** the prelude integer methods (`language.md` §13.1, semantics in `num.md` 6.1) and the new Tier 1 `std/num`.
- **L-math-6.** **Resolved (Q161):** `1.0 / 0.0` folds to `+inf` and `0.0 / 0.0` to NaN in a float constant expression (`spec/language.md` §4.1, Q119), so the constants stay folded constants; they lower to `INFINITY`, `-INFINITY` and `NAN` of `<math.h>`, and a folded `NAN` is the positive canonical quiet NaN.
