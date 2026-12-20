// ============================================================================
// STATUS: RUNTIME-TESTED — verified with `safec check` and `compiler/tests/stdlib/`.
// (compiler/tests/stdlib/ok_std_math.sh, ok_std_math_p2.sh).  Transcendentals use the selected
// math binding (default bundled CORE-MATH); exact operations use exact/*.c.
//
// Spec:         spec/lib/math.md, spec/bindings.md §5
// Bindings:     math binding (`sc_math_*`, default bundled CORE-MATH)
// Revisit for:  M8 CORE-MATH golden corpus tests; M7 Ord laws on min/max/clamp.
//
// REVISIT-M7-RULES:
//   - clamp(T, x, lo, hi): requires(lo <= hi); ensures((r) => lo <= r && r <= hi) by proof.
//   - min(T, a, b): ensures((r) => r <= a && r <= b) by proof.
//   - max(T, a, b): ensures((r) => a <= r && b <= r) by proof.
//   - dot: requires(a.len == b.len).
//   - Note per spec/rules.md §C.5: f32/f64 transcendentals are excluded from `by proof`.
// ============================================================================

pub enum FloatClass { Nan, Infinite, Zero, Subnormal, Normal }

pub const PI: f64 = 3.14159265358979323846;
pub const TAU: f64 = 6.28318530717958647692;
pub const E: f64 = 2.71828182845904523536;
pub const FRAC_PI_2: f64 = 1.57079632679489661923;
pub const FRAC_PI_4: f64 = 0.78539816339744830962;
pub const FRAC_1_PI: f64 = 0.31830988618379067154;
pub const SQRT_2: f64 = 1.41421356237309504880;
pub const LN_2: f64 = 0.69314718055994530942;
pub const LN_10: f64 = 2.30258509299404568402;
pub const LOG2_E: f64 = 1.44269504088896340736;
pub const LOG10_E: f64 = 0.43429448190325182765;
pub const INFINITY: f64 = 1.0 / 0.0;
pub const NEG_INFINITY: f64 = -1.0 / 0.0;
pub const NAN: f64 = 0.0 / 0.0;
pub const F64_MAX: f64 = 1.7976931348623157e308;
pub const F64_MIN_POSITIVE: f64 = 2.2250738585072014e-308;
pub const F64_MIN_SUBNORMAL: f64 = 5e-324;
pub const F64_EPSILON: f64 = 2.220446049250313e-16;

pub const PI_F32: f32 = 3.1415927;
pub const TAU_F32: f32 = 6.2831855;
pub const E_F32: f32 = 2.7182817;
pub const INFINITY_F32: f32 = 1.0 / 0.0;
pub const NEG_INFINITY_F32: f32 = -1.0 / 0.0;
pub const NAN_F32: f32 = 0.0 / 0.0;
pub const F32_MAX: f32 = 3.4028235e38;
pub const F32_MIN_POSITIVE: f32 = 1.17549435e-38;
pub const F32_MIN_SUBNORMAL: f32 = 1e-45;
pub const F32_EPSILON: f32 = 1.1920929e-7;

// Legacy spellings kept for source compatibility with the draft module.
pub const LN2: f64 = LN_2;
pub const SQRT2: f64 = SQRT_2;

union F64Bits { f: f64, u: u64 }
union F32Bits { f: f32, u: u32 }

extern "C" {
    fn sc_math_sin(x: f64) -> f64;
    fn sc_math_cos(x: f64) -> f64;
    fn sc_math_tan(x: f64) -> f64;
    fn sc_math_asin(x: f64) -> f64;
    fn sc_math_acos(x: f64) -> f64;
    fn sc_math_atan(x: f64) -> f64;
    fn sc_math_atan2(y: f64, x: f64) -> f64;
    fn sc_math_sinh(x: f64) -> f64;
    fn sc_math_cosh(x: f64) -> f64;
    fn sc_math_tanh(x: f64) -> f64;
    fn sc_math_asinh(x: f64) -> f64;
    fn sc_math_acosh(x: f64) -> f64;
    fn sc_math_atanh(x: f64) -> f64;
    fn sc_math_exp(x: f64) -> f64;
    fn sc_math_exp2(x: f64) -> f64;
    fn sc_math_expm1(x: f64) -> f64;
    fn sc_math_log(x: f64) -> f64;
    fn sc_math_log2(x: f64) -> f64;
    fn sc_math_log10(x: f64) -> f64;
    fn sc_math_log1p(x: f64) -> f64;
    fn sc_math_pow(x: f64, y: f64) -> f64;
    fn sc_math_cbrt(x: f64) -> f64;
    fn sc_math_hypot(x: f64, y: f64) -> f64;
    fn sc_math_sqrt(x: f64) -> f64;
    fn sc_math_fabs(x: f64) -> f64;
    fn sc_math_copysign(x: f64, y: f64) -> f64;
    fn sc_math_floor(x: f64) -> f64;
    fn sc_math_ceil(x: f64) -> f64;
    fn sc_math_trunc(x: f64) -> f64;
    fn sc_math_round(x: f64) -> f64;
    fn sc_math_round_even(x: f64) -> f64;
    fn sc_math_fmod(x: f64, y: f64) -> f64;
    fn sc_math_fmin(x: f64, y: f64) -> f64;
    fn sc_math_fmax(x: f64, y: f64) -> f64;
    fn sc_math_fma(a: f64, b: f64, c: f64) -> f64;
    fn sc_math_ldexp(x: f64, e: c_int) -> f64;
    fn sc_math_frexp(x: f64, e: ptr c_int) -> f64;
    fn sc_math_modf(x: f64, i: ptr f64) -> f64;

    fn sc_math_sinf(x: f32) -> f32;
    fn sc_math_cosf(x: f32) -> f32;
    fn sc_math_tanf(x: f32) -> f32;
    fn sc_math_asinf(x: f32) -> f32;
    fn sc_math_acosf(x: f32) -> f32;
    fn sc_math_atanf(x: f32) -> f32;
    fn sc_math_atan2f(y: f32, x: f32) -> f32;
    fn sc_math_sinhf(x: f32) -> f32;
    fn sc_math_coshf(x: f32) -> f32;
    fn sc_math_tanhf(x: f32) -> f32;
    fn sc_math_asinhf(x: f32) -> f32;
    fn sc_math_acoshf(x: f32) -> f32;
    fn sc_math_atanhf(x: f32) -> f32;
    fn sc_math_expf(x: f32) -> f32;
    fn sc_math_exp2f(x: f32) -> f32;
    fn sc_math_expm1f(x: f32) -> f32;
    fn sc_math_logf(x: f32) -> f32;
    fn sc_math_log2f(x: f32) -> f32;
    fn sc_math_log10f(x: f32) -> f32;
    fn sc_math_log1pf(x: f32) -> f32;
    fn sc_math_powf(x: f32, y: f32) -> f32;
    fn sc_math_cbrtf(x: f32) -> f32;
    fn sc_math_hypotf(x: f32, y: f32) -> f32;
    fn sc_math_sqrtf(x: f32) -> f32;
    fn sc_math_fabsf(x: f32) -> f32;
    fn sc_math_copysignf(x: f32, y: f32) -> f32;
    fn sc_math_floorf(x: f32) -> f32;
    fn sc_math_ceilf(x: f32) -> f32;
    fn sc_math_truncf(x: f32) -> f32;
    fn sc_math_roundf(x: f32) -> f32;
    fn sc_math_round_evenf(x: f32) -> f32;
    fn sc_math_fmodf(x: f32, y: f32) -> f32;
    fn sc_math_fminf(x: f32, y: f32) -> f32;
    fn sc_math_fmaxf(x: f32, y: f32) -> f32;
    fn sc_math_fmaf(a: f32, b: f32, c: f32) -> f32;
    fn sc_math_ldexpf(x: f32, e: c_int) -> f32;
    fn sc_math_frexpf(x: f32, e: ptr c_int) -> f32;
    fn sc_math_modff(x: f32, i: ptr f32) -> f32;
}

// ---- Classification and bits ----

pub fn is_nan(x: f64) -> bool { return x != x; }
pub fn is_nanf(x: f32) -> bool { return x != x; }
pub fn is_inf(x: f64) -> bool {
    return x > 1.7976931348623157e308 || x < -1.7976931348623157e308;
}
pub fn is_inff(x: f32) -> bool {
    return x > 3.4028235e38 || x < -3.4028235e38;
}
pub fn is_finite(x: f64) -> bool { return !is_nan(x) && !is_inf(x); }
pub fn is_finitef(x: f32) -> bool { return !is_nanf(x) && !is_inff(x); }
pub fn is_normal(x: f64) -> bool {
    if is_nan(x) || is_inf(x) || x == 0.0 { return false; }
    return fabs(x) >= 2.2250738585072014e-308;
}
pub fn is_normalf(x: f32) -> bool {
    if is_nanf(x) || is_inff(x) || x == 0.0 { return false; }
    return fabsf(x) >= 1.17549435e-38;
}
pub fn is_sign_negative(x: f64) -> bool {
    var b: F64Bits;
    b.f = x;
    unsafe { return (b.u >> 63) != 0; }
}
pub fn is_sign_negativef(x: f32) -> bool {
    var b: F32Bits;
    b.f = x;
    unsafe { return (b.u >> 31) != 0; }
}
pub fn classify(x: f64) -> FloatClass {
    if is_nan(x) { return FloatClass.Nan; }
    if is_inf(x) { return FloatClass.Infinite; }
    if x == 0.0 { return FloatClass.Zero; }
    if fabs(x) < 2.2250738585072014e-308 { return FloatClass.Subnormal; }
    return FloatClass.Normal;
}
pub fn classifyf(x: f32) -> FloatClass {
    if is_nanf(x) { return FloatClass.Nan; }
    if is_inff(x) { return FloatClass.Infinite; }
    if x == 0.0 { return FloatClass.Zero; }
    if fabsf(x) < 1.17549435e-38 { return FloatClass.Subnormal; }
    return FloatClass.Normal;
}
pub fn to_bits(x: f64) -> u64 {
    var b: F64Bits;
    b.f = x;
    unsafe { return b.u; }
}
pub fn from_bits(b: u64) -> f64 {
    var k: F64Bits;
    k.u = b;
    unsafe { return k.f; }
}
pub fn to_bitsf(x: f32) -> u32 {
    var b: F32Bits;
    b.f = x;
    unsafe { return b.u; }
}
pub fn from_bitsf(b: u32) -> f32 {
    var k: F32Bits;
    k.u = b;
    unsafe { return k.f; }
}

// ---- Sign and extremes ----

pub fn fabs(x: f64) -> f64 { unsafe { return sc_math_fabs(x); } }
pub fn abs(x: f64) -> f64 { return fabs(x); }
pub fn fabsf(x: f32) -> f32 { unsafe { return sc_math_fabsf(x); } }
pub fn absf(x: f32) -> f32 { return fabsf(x); }
pub fn copysign(x: f64, y: f64) -> f64 { unsafe { return sc_math_copysign(x, y); } }
pub fn copysignf(x: f32, y: f32) -> f32 { unsafe { return sc_math_copysignf(x, y); } }
pub fn signum(x: f64) -> f64 {
    if is_nan(x) { return x; }
    if is_sign_negative(x) { return -1.0; }
    return 1.0;
}
pub fn signumf(x: f32) -> f32 {
    if is_nanf(x) { return x; }
    if is_sign_negativef(x) { return -1.0; }
    return 1.0;
}
pub fn fmin(x: f64, y: f64) -> f64 { unsafe { return sc_math_fmin(x, y); } }
pub fn fmax(x: f64, y: f64) -> f64 { unsafe { return sc_math_fmax(x, y); } }
pub fn fminf(x: f32, y: f32) -> f32 { unsafe { return sc_math_fminf(x, y); } }
pub fn fmaxf(x: f32, y: f32) -> f32 { unsafe { return sc_math_fmaxf(x, y); } }
pub fn fclamp(x: f64, lo: f64, hi: f64) -> f64 {
    if !(lo <= hi) { trap("math.fclamp: lo > hi or NaN bound"); }
    if x != x { return x; }
    return fmin(fmax(x, lo), hi);
}
pub fn fclampf(x: f32, lo: f32, hi: f32) -> f32 {
    if !(lo <= hi) { trap("math.fclampf: lo > hi or NaN bound"); }
    if x != x { return x; }
    return fminf(fmaxf(x, lo), hi);
}

// Generic ordered helpers (spec/lib/math.md Generic ordered helpers).
pub fn min(T: type, a: T, b: T) -> T where Ord(T) {
    if PartialOrd.lt(&b, &a) { return b; }
    return a;
}
pub fn max(T: type, a: T, b: T) -> T where Ord(T) {
    if PartialOrd.lt(&a, &b) { return b; }
    return a;
}
pub fn clamp(T: type, x: T, lo: T, hi: T) -> T where Ord(T) {
    if PartialOrd.lt(&hi, &lo) { trap("math.clamp: lo > hi"); }
    if PartialOrd.lt(&x, &lo) { return lo; }
    if PartialOrd.lt(&hi, &x) { return hi; }
    return x;
}

// ---- Rounding (exact) ----

pub fn floor(x: f64) -> f64 { unsafe { return sc_math_floor(x); } }
pub fn ceil(x: f64) -> f64 { unsafe { return sc_math_ceil(x); } }
pub fn trunc(x: f64) -> f64 { unsafe { return sc_math_trunc(x); } }
pub fn round(x: f64) -> f64 { unsafe { return sc_math_round(x); } }
pub fn round_even(x: f64) -> f64 { unsafe { return sc_math_round_even(x); } }
pub fn floorf(x: f32) -> f32 { unsafe { return sc_math_floorf(x); } }
pub fn ceilf(x: f32) -> f32 { unsafe { return sc_math_ceilf(x); } }
pub fn truncf(x: f32) -> f32 { unsafe { return sc_math_truncf(x); } }
pub fn roundf(x: f32) -> f32 { unsafe { return sc_math_roundf(x); } }
pub fn round_evenf(x: f32) -> f32 { unsafe { return sc_math_round_evenf(x); } }
pub fn fract(x: f64) -> f64 {
    if x == 0.0 { return x; }
    return x - trunc(x);
}
pub fn fractf(x: f32) -> f32 {
    if x == 0.0 { return x; }
    return x - truncf(x);
}
pub fn modf(x: f64) -> (f64, f64) {
    var ip: f64 = 0.0;
    unsafe {
        const fp: f64 = sc_math_modf(x, ^ip as ptr f64);
        return (fp, ip);
    }
}
pub fn modff(x: f32) -> (f32, f32) {
    var ip: f32 = 0.0;
    unsafe {
        const fp: f32 = sc_math_modff(x, ^ip as ptr f32);
        return (fp, ip);
    }
}

// ---- Remainder, scaling and fused operations ----

pub fn fmod(x: f64, y: f64) -> f64 { unsafe { return sc_math_fmod(x, y); } }
pub fn fmodf(x: f32, y: f32) -> f32 { unsafe { return sc_math_fmodf(x, y); } }
pub fn fma(a: f64, b: f64, c: f64) -> f64 { unsafe { return sc_math_fma(a, b, c); } }
pub fn fmaf(a: f32, b: f32, c: f32) -> f32 { unsafe { return sc_math_fmaf(a, b, c); } }
pub fn ldexp(x: f64, e: i32) -> f64 { unsafe { return sc_math_ldexp(x, e as c_int); } }
pub fn ldexpf(x: f32, e: i32) -> f32 { unsafe { return sc_math_ldexpf(x, e as c_int); } }
pub fn frexp(x: f64) -> (f64, i32) {
    var e: c_int = 0;
    unsafe {
        const m: f64 = sc_math_frexp(x, ^e as ptr c_int);
        return (m, e as i32);
    }
}
pub fn frexpf(x: f32) -> (f32, i32) {
    var e: c_int = 0;
    unsafe {
        const m: f32 = sc_math_frexpf(x, ^e as ptr c_int);
        return (m, e as i32);
    }
}

// ---- Powers, roots, exponentials and logarithms ----

pub fn sqrt(x: f64) -> f64 { unsafe { return sc_math_sqrt(x); } }
pub fn cbrt(x: f64) -> f64 { unsafe { return sc_math_cbrt(x); } }
pub fn hypot(x: f64, y: f64) -> f64 { unsafe { return sc_math_hypot(x, y); } }
pub fn pow(x: f64, y: f64) -> f64 { unsafe { return sc_math_pow(x, y); } }
pub fn powi(x: f64, n: i32) -> f64 { return pow(x, n as f64); }
pub fn exp(x: f64) -> f64 { unsafe { return sc_math_exp(x); } }
pub fn exp2(x: f64) -> f64 { unsafe { return sc_math_exp2(x); } }
pub fn expm1(x: f64) -> f64 { unsafe { return sc_math_expm1(x); } }
pub fn log(x: f64) -> f64 { unsafe { return sc_math_log(x); } }
pub fn log2(x: f64) -> f64 { unsafe { return sc_math_log2(x); } }
pub fn log10(x: f64) -> f64 { unsafe { return sc_math_log10(x); } }
pub fn log1p(x: f64) -> f64 { unsafe { return sc_math_log1p(x); } }
pub fn sqrtf(x: f32) -> f32 { unsafe { return sc_math_sqrtf(x); } }
pub fn cbrtf(x: f32) -> f32 { unsafe { return sc_math_cbrtf(x); } }
pub fn hypotf(x: f32, y: f32) -> f32 { unsafe { return sc_math_hypotf(x, y); } }
pub fn powf(x: f32, y: f32) -> f32 { unsafe { return sc_math_powf(x, y); } }
pub fn powif(x: f32, n: i32) -> f32 { return pow(x as f64, n as f64) as f32; }
pub fn expf(x: f32) -> f32 { unsafe { return sc_math_expf(x); } }
pub fn exp2f(x: f32) -> f32 { unsafe { return sc_math_exp2f(x); } }
pub fn expm1f(x: f32) -> f32 { unsafe { return sc_math_expm1f(x); } }
pub fn logf(x: f32) -> f32 { unsafe { return sc_math_logf(x); } }
pub fn log2f(x: f32) -> f32 { unsafe { return sc_math_log2f(x); } }
pub fn log10f(x: f32) -> f32 { unsafe { return sc_math_log10f(x); } }
pub fn log1pf(x: f32) -> f32 { unsafe { return sc_math_log1pf(x); } }

// ---- Trigonometric and hyperbolic functions ----

pub fn sin(x: f64) -> f64 { unsafe { return sc_math_sin(x); } }
pub fn cos(x: f64) -> f64 { unsafe { return sc_math_cos(x); } }
pub fn tan(x: f64) -> f64 { unsafe { return sc_math_tan(x); } }
pub fn asin(x: f64) -> f64 { unsafe { return sc_math_asin(x); } }
pub fn acos(x: f64) -> f64 { unsafe { return sc_math_acos(x); } }
pub fn atan(x: f64) -> f64 { unsafe { return sc_math_atan(x); } }
pub fn atan2(y: f64, x: f64) -> f64 { unsafe { return sc_math_atan2(y, x); } }
pub fn sinh(x: f64) -> f64 { unsafe { return sc_math_sinh(x); } }
pub fn cosh(x: f64) -> f64 { unsafe { return sc_math_cosh(x); } }
pub fn tanh(x: f64) -> f64 { unsafe { return sc_math_tanh(x); } }
pub fn asinh(x: f64) -> f64 { unsafe { return sc_math_asinh(x); } }
pub fn acosh(x: f64) -> f64 { unsafe { return sc_math_acosh(x); } }
pub fn atanh(x: f64) -> f64 { unsafe { return sc_math_atanh(x); } }
pub fn sin_cos(x: f64) -> (f64, f64) { return (sin(x), cos(x)); }
pub fn to_radians(deg: f64) -> f64 { return deg * (PI / 180.0); }
pub fn to_degrees(rad: f64) -> f64 { return rad * (180.0 / PI); }
pub fn sinf(x: f32) -> f32 { unsafe { return sc_math_sinf(x); } }
pub fn cosf(x: f32) -> f32 { unsafe { return sc_math_cosf(x); } }
pub fn tanf(x: f32) -> f32 { unsafe { return sc_math_tanf(x); } }
pub fn asinf(x: f32) -> f32 { unsafe { return sc_math_asinf(x); } }
pub fn acosf(x: f32) -> f32 { unsafe { return sc_math_acosf(x); } }
pub fn atanf(x: f32) -> f32 { unsafe { return sc_math_atanf(x); } }
pub fn atan2f(y: f32, x: f32) -> f32 { unsafe { return sc_math_atan2f(y, x); } }
pub fn sinhf(x: f32) -> f32 { unsafe { return sc_math_sinhf(x); } }
pub fn coshf(x: f32) -> f32 { unsafe { return sc_math_coshf(x); } }
pub fn tanhf(x: f32) -> f32 { unsafe { return sc_math_tanhf(x); } }
pub fn asinhf(x: f32) -> f32 { unsafe { return sc_math_asinhf(x); } }
pub fn acoshf(x: f32) -> f32 { unsafe { return sc_math_acoshf(x); } }
pub fn atanhf(x: f32) -> f32 { unsafe { return sc_math_atanhf(x); } }
pub fn sin_cosf(x: f32) -> (f32, f32) { return (sinf(x), cosf(x)); }
pub fn to_radiansf(deg: f32) -> f32 { return deg * (PI_F32 / 180.0); }
pub fn to_degreesf(rad: f32) -> f32 { return rad * (180.0 / PI_F32); }

// ---- Deterministic Q203 reductions (8 interleaved accumulators + tree) ----

pub fn sum_ordered(xs: []f64) -> f64 {
    var acc: f64 = 0.0;
    var i: usize = 0;
    while i < xs.len { acc = acc + xs[i]; i = i + 1; }
    return acc;
}
pub fn sum(xs: []f64) -> f64 {
    var acc: [8]f64;
    var i: usize = 0;
    while i < xs.len {
        acc[i & 7] = acc[i & 7] + xs[i];
        i = i + 1;
    }
    return ((acc[0] + acc[1]) + (acc[2] + acc[3])) + ((acc[4] + acc[5]) + (acc[6] + acc[7]));
}
pub fn dot(a: []f64, b: []f64) -> f64 {
    if a.len != b.len { trap("math.dot: slice lengths differ"); }
    var acc: [8]f64;
    var i: usize = 0;
    while i < a.len {
        acc[i & 7] = acc[i & 7] + a[i] * b[i];
        i = i + 1;
    }
    return ((acc[0] + acc[1]) + (acc[2] + acc[3])) + ((acc[4] + acc[5]) + (acc[6] + acc[7]));
}
pub fn norm2(xs: []f64) -> f64 { return sqrt(dot(xs, xs)); }

pub fn sum_orderedf(xs: []f32) -> f32 {
    var acc: f32 = 0.0;
    var i: usize = 0;
    while i < xs.len { acc = acc + xs[i]; i = i + 1; }
    return acc;
}
pub fn sumf(xs: []f32) -> f32 {
    var acc: [8]f32;
    var i: usize = 0;
    while i < xs.len {
        acc[i & 7] = acc[i & 7] + xs[i];
        i = i + 1;
    }
    return ((acc[0] + acc[1]) + (acc[2] + acc[3])) + ((acc[4] + acc[5]) + (acc[6] + acc[7]));
}
pub fn dotf(a: []f32, b: []f32) -> f32 {
    if a.len != b.len { trap("math.dotf: slice lengths differ"); }
    var acc: [8]f32;
    var i: usize = 0;
    while i < a.len {
        acc[i & 7] = acc[i & 7] + a[i] * b[i];
        i = i + 1;
    }
    return ((acc[0] + acc[1]) + (acc[2] + acc[3])) + ((acc[4] + acc[5]) + (acc[6] + acc[7]));
}
pub fn norm2f(xs: []f32) -> f32 { return sqrtf(dotf(xs, xs)); }
