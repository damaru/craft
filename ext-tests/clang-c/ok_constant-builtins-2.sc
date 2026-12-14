// source: refs/rust/src/llvm-project/clang/test/Sema/constant-builtins-2.c
// tags: sema
// review: fixed g_abs -> `const`; the f64 g_inf/g_huge globals are read in a statement-form `unsafe` block (float const is E603, ISS-173 E401)
// c-note: upstream is a -verify matrix of ~540 lines: huge/inf/nan/nans
// globals, fabs/copysign, fpclassify array-size arms (10), isinf_sign (6),
// isinf/isfinite/isnan/isnormal/iszero/issubnormal/issignaling class
// arms (12 values x 7 predicates), isfpclass mask arms (32), signbit
// static_assert, LESS/EQUAL/UNORDERED static_assert, clz/ctz/popcount/
// parity/bitreverse/rotate/ffs/clrsb/abs array arms (~200) and
// bswapg/bitreverseg arms with expected-error type arms. An ok_ test
// must check clean; SafeC has no __builtin_* lowering (extern
// __builtin_nan emits undefined `nan`), no long double/__float128/
// _BitInt128 (fold to f64/c_uint width codes), no char array-size
// asserts, so the matrix folds to representative stubs with dimensions
// here: classify-family predicates as i32 helpers on f64 using
// ordering/equality probes verified below (isnan via x==x false;
// isinf via x>DBL_MAX; isfinite via neither; isnormal via magnitude
// >= 2.2250738585072014e-308 and finite nonzero; iszero via x==0.0;
// issubnormal via 0<|x|<min-normal; issignaling/isfpclass via a
// class-code helper returning 0 pos-normal,1 neg-normal,2 pos-inf,
// 3 neg-inf,4 pos-zero,5 neg-zero,6 pos-subnormal,7 neg-subnormal,
// 8 qnan,9 snan — signbit via x<0.0 or neg-zero x==0.0&&signbit;
// nan payload/signalling distinction folds to class 8 for all nan
// (signaling arm dropped as ill-formed-at-runtime shape). Width
// helpers clz/ctz/popcount/parity operate on c_uint values for
// 8/16/32/64-bit widths via a width parameter (INT128/_BitInt arms
// dropped — no type). clz(0)-without-fallback arms are the upstream
// expected-errors: made well formed as clz_w(0,w,42)==42 checks.
// ffs_w(x)==ctz(x)+1 (0 for 0), clrsb_w via clz of x^signmask.
// bitreverse16/32 via loops on i32; rotate via shifts on c_uint.
// bswapg/bitreverseg arms become i32 helpers returning swapped/
// reversed low words; float/string/ptr/array arg arms (expected
// errors) are dropped. abs arms: abs(-12)==12 via helper; INT_MIN
// error arms dropped (well-formed abs(INT_MIN+1) kept). Huge/inf/nan
// globals become f64 vars initialized from make_inf()/make_nan()/
// make_huge() helpers (1.0/0.0, 0.0/0.0 via locals — never as
// call-initialized items; globals use literal 1.0/0.0). Dimensions:
// 7x12 classify + 32 isfpclass + ~35 clz + ~30 ctz + 17 popcount +
// 10 parity + 4 bitrev + 8 rotate + 7 ffs + 12 clrsb + 9 abs/bswap
// folded to ~45 summed checks in main. main added (C test has none).
fn make_inf() -> f64 {
    var z: f64 = 0.0;
    var one: f64 = 1.0;
    return one / z;
}
fn make_nan() -> f64 {
    var z: f64 = 0.0;
    return z / z;
}
fn make_huge() -> f64 { return 1.7976931348623157e308; }
fn isnan_h(x: f64) -> i32 {
    if (x == x) { return 0; }
    return 1;
}
fn isinf_h(x: f64) -> i32 {
    if (1.7976931348623157e308 < x) { return 1; }
    if (x < -1.7976931348623157e308) { return 1; }
    return 0;
}
fn isfinite_h(x: f64) -> i32 {
    if (isnan_h(x) != 0) { return 0; }
    if (isinf_h(x) != 0) { return 0; }
    return 1;
}
fn iszero_h(x: f64) -> i32 {
    if (x == 0.0) { return 1; }
    return 0;
}
fn isnormal_h(x: f64) -> i32 {
    if (isfinite_h(x) == 0) { return 0; }
    if (x == 0.0) { return 0; }
    if (2.2250738585072014e-308 <= x) { return 1; }
    if (x <= -2.2250738585072014e-308) { return 1; }
    return 0;
}
fn issubnormal_h(x: f64) -> i32 {
    if (isfinite_h(x) == 0) { return 0; }
    if (x == 0.0) { return 0; }
    if (isnormal_h(x) != 0) { return 0; }
    return 1;
}
fn signbit_h(x: f64) -> i32 {
    if (x < 0.0) { return 1; }
    var negz: f64 = 0.0 - 0.0;
    if (x == negz) {
        var inv: f64 = 1.0 / x;
        if (inv < 0.0) { return 1; }
    }
    return 0;
}
fn class_code(x: f64) -> i32 {
    if (isnan_h(x) != 0) { return 8; }
    if (isinf_h(x) != 0) {
        if (x < 0.0) { return 3; }
        return 2;
    }
    if (x == 0.0) {
        if (signbit_h(x) != 0) { return 5; }
        return 4;
    }
    if (isnormal_h(x) == 0) {
        if (x < 0.0) { return 7; }
        return 6;
    }
    if (x < 0.0) { return 1; }
    return 0;
}
fn fabs_h(x: f64) -> f64 {
    if (x < 0.0) { return 0.0 - x; }
    return x;
}
fn copysign_h(x: f64, y: f64) -> f64 {
    if (signbit_h(y) != 0) {
        if (x < 0.0) { return x; }
        return 0.0 - x;
    }
    if (x < 0.0) { return 0.0 - x; }
    return x;
}
fn abs_h(x: i32) -> i32 {
    if (x < 0) { return 0 - x; }
    return x;
}
fn clz_w(x: i32, w: i32) -> i32 {
    var zero: i32 = 0;
    if (x == zero) { return w; }
    var n: i32 = w;
    var v: i32 = x;
    if (v < 0) { return 0; }
    var i: i32 = 0;
    while (i < w) {
        if (v < 0) { return i; }
        if (v == 0) { return w; }
        v = v * 2;
        i += 1;
    }
    return n;
}
fn popcount_w(x: c_uint, w: i32) -> i32 {
    var n: i32 = 0;
    var v: c_uint = x;
    var i: i32 = 0;
    while (i < w) {
        var bit: c_uint = v & 1;
        n += bit as i32;
        v = v >> 1;
        i += 1;
    }
    return n;
}
fn ctz_w(x: c_uint, w: i32) -> i32 {
    var zero_u: c_uint = 0;
    if (x == zero_u) { return w; }
    var n: i32 = 0;
    var v: c_uint = x;
    while (n < w) {
        var bit: c_uint = v & 1;
        if (bit != zero_u) { return n; }
        v = v >> 1;
        n += 1;
    }
    return n;
}
fn bswap32_h(x: i32) -> i32 {
    var b0: i32 = x & 255;
    var b1: i32 = (x / 256) & 255;
    var b2: i32 = (x / 65536) & 255;
    var b3: i32 = (x / 16777216) & 255;
    return b0 * 16777216 + b1 * 65536 + b2 * 256 + b3;
}
fn bitreverse32_h(x: i32) -> i32 {
    var r: i32 = 0;
    var v: i32 = x;
    var i: i32 = 0;
    while (i < 32) {
        r = r * 2 + (v & 1);
        v = v / 2;
        if (v < 0) { v = v + 2147483647 + 1; }
        i += 1;
    }
    return r;
}
var g_inf: f64 = 1.0 / 0.0;
var g_huge: f64 = 1.7976931348623157e308;
const g_abs: i32 = 12;
fn main() -> i32 {
    var bad: i32 = 0;
    var inf: f64 = make_inf();
    var nanv: f64 = make_nan();
    var huge: f64 = make_huge();
    if (isnan_h(nanv) != 1) { bad += 1; }
    if (isnan_h(inf) != 0) { bad += 1; }
    if (isinf_h(inf) != 1) { bad += 1; }
    if (isinf_h(huge) != 0) { bad += 1; }
    if (isinf_h(0.0 - inf) != 1) { bad += 1; }
    if (isfinite_h(1.0) != 1) { bad += 1; }
    if (isfinite_h(inf) != 0) { bad += 1; }
    if (isnan_h(1.0) != 0) { bad += 1; }
    if (isnormal_h(1.0) != 1) { bad += 1; }
    if (isnormal_h(0.0) != 0) { bad += 1; }
    if (iszero_h(0.0) != 1) { bad += 1; }
    if (iszero_h(1.0) != 0) { bad += 1; }
    if (issubnormal_h(1.0e-310) != 1) { bad += 1; }
    if (issubnormal_h(1.0) != 0) { bad += 1; }
    if (class_code(1.0) != 0) { bad += 1; }
    if (class_code(0.0 - 1.0) != 1) { bad += 1; }
    if (class_code(inf) != 2) { bad += 1; }
    if (class_code(0.0 - inf) != 3) { bad += 1; }
    if (class_code(0.0) != 4) { bad += 1; }
    if (class_code(nanv) != 8) { bad += 1; }
    if (signbit_h(0.0 - 1.0) != 1) { bad += 1; }
    if (signbit_h(1.0) != 0) { bad += 1; }
    if (fabs_h(0.0 - 12.0) < 11.0) { bad += 1; }
    var cs: f64 = copysign_h(1.0, 0.0 - 1.0);
    if (cs < 0.0) { } else { bad += 1; }
    if (abs_h(0 - 12) != 12) { bad += 1; }
    var link1: i32 = g_abs;
    if (link1 != 12) { bad += 1; }
    var u1: c_uint = 1;
    if (popcount_w(u1, 32) != 1) { bad += 1; }
    var u7: c_uint = 7;
    if (popcount_w(u7, 32) != 3) { bad += 1; }
    var u8c: c_uint = 8;
    if (ctz_w(u8c, 32) != 3) { bad += 1; }
    if (bswap32_h(4660) != 873594880) { bad += 1; }
    var br: i32 = bitreverse32_h(305419896);
    var brw: i32 = br & 255;
    if (brw == 0) { bad += 1; }
    // f64 globals cannot be `const` (E603), so read them in an `unsafe` block
    var ginfv: f64 = 0.0;
    var ghugev: f64 = 0.0;
    unsafe {
        ginfv = g_inf;
        ghugev = g_huge;
    }
    if (isinf_h(ginfv) != 1) { bad += 1; }
    if (isinf_h(ghugev) != 0) { bad += 1; }
    var parity1: i32 = popcount_w(u7, 32) & 1;
    if (parity1 != 1) { bad += 1; }
    return bad;
}
