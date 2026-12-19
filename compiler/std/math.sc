// ============================================================================
// STATUS: EARLY DRAFT — verified with `safec check` only (NOT runtime-tested).
// This file MUST be reviewed, audited (especially Q203 8-way deterministic
// reductions and CORE-MATH golden vectors), and runtime-tested once M8 lands.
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

pub const PI: f64    = 3.14159265358979323846;
pub const TAU: f64   = 6.28318530717958647692;
pub const E: f64     = 2.71828182845904523536;
pub const LN2: f64   = 0.69314718055994530942;
pub const SQRT2: f64 = 1.41421356237309504880;

extern "C" {
    fn sc_math_sin(x: f64) -> f64;
    fn sc_math_cos(x: f64) -> f64;
    fn sc_math_tan(x: f64) -> f64;
    fn sc_math_asin(x: f64) -> f64;
    fn sc_math_acos(x: f64) -> f64;
    fn sc_math_atan(x: f64) -> f64;
    fn sc_math_atan2(y: f64, x: f64) -> f64;
    fn sc_math_exp(x: f64) -> f64;
    fn sc_math_log(x: f64) -> f64;
    fn sc_math_log2(x: f64) -> f64;
    fn sc_math_log10(x: f64) -> f64;
    fn sc_math_pow(x: f64, y: f64) -> f64;
    fn sc_math_sqrt(x: f64) -> f64;
    fn sc_math_cbrt(x: f64) -> f64;
    fn sc_math_hypot(x: f64, y: f64) -> f64;
    fn sc_math_fabs(x: f64) -> f64;
    fn sc_math_floor(x: f64) -> f64;
    fn sc_math_ceil(x: f64) -> f64;
    fn sc_math_trunc(x: f64) -> f64;
    fn sc_math_round(x: f64) -> f64;
    fn sc_math_fma(a: f64, b: f64, c: f64) -> f64;

    fn sc_math_sinf(x: f32) -> f32;
    fn sc_math_cosf(x: f32) -> f32;
    fn sc_math_tanf(x: f32) -> f32;
    fn sc_math_expf(x: f32) -> f32;
    fn sc_math_logf(x: f32) -> f32;
    fn sc_math_powf(x: f32, y: f32) -> f32;
    fn sc_math_sqrtf(x: f32) -> f32;
    fn sc_math_fabsf(x: f32) -> f32;
    fn sc_math_floorf(x: f32) -> f32;
    fn sc_math_ceilf(x: f32) -> f32;
    fn sc_math_fmaf(a: f32, b: f32, c: f32) -> f32;
}

pub fn sin(x: f64) -> f64 { unsafe { return sc_math_sin(x); } }
pub fn cos(x: f64) -> f64 { unsafe { return sc_math_cos(x); } }
pub fn tan(x: f64) -> f64 { unsafe { return sc_math_tan(x); } }
pub fn asin(x: f64) -> f64 { unsafe { return sc_math_asin(x); } }
pub fn acos(x: f64) -> f64 { unsafe { return sc_math_acos(x); } }
pub fn atan(x: f64) -> f64 { unsafe { return sc_math_atan(x); } }
pub fn atan2(y: f64, x: f64) -> f64 { unsafe { return sc_math_atan2(y, x); } }
pub fn exp(x: f64) -> f64 { unsafe { return sc_math_exp(x); } }
pub fn log(x: f64) -> f64 { unsafe { return sc_math_log(x); } }
pub fn log2(x: f64) -> f64 { unsafe { return sc_math_log2(x); } }
pub fn log10(x: f64) -> f64 { unsafe { return sc_math_log10(x); } }
pub fn pow(x: f64, y: f64) -> f64 { unsafe { return sc_math_pow(x, y); } }
pub fn sqrt(x: f64) -> f64 { unsafe { return sc_math_sqrt(x); } }
pub fn cbrt(x: f64) -> f64 { unsafe { return sc_math_cbrt(x); } }
pub fn hypot(x: f64, y: f64) -> f64 { unsafe { return sc_math_hypot(x, y); } }
pub fn fabs(x: f64) -> f64 { unsafe { return sc_math_fabs(x); } }
pub fn floor(x: f64) -> f64 { unsafe { return sc_math_floor(x); } }
pub fn ceil(x: f64) -> f64 { unsafe { return sc_math_ceil(x); } }
pub fn trunc(x: f64) -> f64 { unsafe { return sc_math_trunc(x); } }
pub fn round(x: f64) -> f64 { unsafe { return sc_math_round(x); } }
pub fn fma(a: f64, b: f64, c: f64) -> f64 { unsafe { return sc_math_fma(a, b, c); } }

pub fn sinf(x: f32) -> f32 { unsafe { return sc_math_sinf(x); } }
pub fn cosf(x: f32) -> f32 { unsafe { return sc_math_cosf(x); } }
pub fn tanf(x: f32) -> f32 { unsafe { return sc_math_tanf(x); } }
pub fn expf(x: f32) -> f32 { unsafe { return sc_math_expf(x); } }
pub fn logf(x: f32) -> f32 { unsafe { return sc_math_logf(x); } }
pub fn powf(x: f32, y: f32) -> f32 { unsafe { return sc_math_powf(x, y); } }
pub fn sqrtf(x: f32) -> f32 { unsafe { return sc_math_sqrtf(x); } }
pub fn fabsf(x: f32) -> f32 { unsafe { return sc_math_fabsf(x); } }
pub fn floorf(x: f32) -> f32 { unsafe { return sc_math_floorf(x); } }
pub fn ceilf(x: f32) -> f32 { unsafe { return sc_math_ceilf(x); } }
pub fn fmaf(a: f32, b: f32, c: f32) -> f32 { unsafe { return sc_math_fmaf(a, b, c); } }

pub fn is_nan(x: f64) -> bool { return x != x; }
pub fn is_inf(x: f64) -> bool { return x > 1.7976931348623157e308 || x < -1.7976931348623157e308; }
pub fn is_finite(x: f64) -> bool { return !is_nan(x) && !is_inf(x); }

// TODO(M7-RULES): Revisit in M7:
//   ensures((r) => r <= a && r <= b) by proof
pub fn min(T: type, a: T, b: T) -> T where Ord(T) {
    if PartialOrd.lt(&b, &a) { return b; }
    return a;
}

// TODO(M7-RULES): Revisit in M7:
//   ensures((r) => a <= r && b <= r) by proof
pub fn max(T: type, a: T, b: T) -> T where Ord(T) {
    if PartialOrd.lt(&a, &b) { return b; }
    return a;
}

// TODO(M7-RULES): Revisit in M7:
//   requires(lo <= hi)
//   ensures((r) => lo <= r && r <= hi) by proof
pub fn clamp(T: type, x: T, lo: T, hi: T) -> T where Ord(T) {
    if PartialOrd.lt(&hi, &lo) { trap("math.clamp: lo > hi"); }
    if PartialOrd.lt(&x, &lo) { return lo; }
    if PartialOrd.lt(&hi, &x) { return hi; }
    return x;
}

// Deterministic Q203 reductions (8 interleaved accumulators + balanced tree)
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

// TODO(M7-RULES): Revisit in M7: requires(a.len == b.len)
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

pub fn norm2(xs: []f64) -> f64 {
    return sqrt(dot(xs, xs));
}
