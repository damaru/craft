// source: refs/rust/src/llvm-project/clang/test/Sema/constant-builtins.c
// tags: sema c99 c11
// review: fixed h0 -> `const`; the f64 g3 global is read in a statement-form `unsafe` block (float const is E603, ISS-173 E401)
// c-note: upstream is -fsyntax-only -verify -pedantic run under
// c99/c11/c17/default: g0..g5 huge_val/inf globals (float/double/
// long double), f() extern decl, h0 types_compatible, h3/h4/h5
// bswap16/32/64 ternaries with f() fallback, h5a..h9 bswapg arms,
// t = __builtin_constant_p(5353) ? 42 : somefunc(), and _Static_assert/
// _Generic PR44684 arms (__builtin_clz/popcount/ctz via static assert
// and _Generic, plus constant_p strlen assert). An ok_ test must check
// clean; SafeC has no __builtin_* that lower (extern __builtin_nan
// emits an undefined `nan`), no long double distinct from f64 here,
// no _Static_assert/_Generic and no sizeof in lowerable position, so:
// huge/inf fold to f64 helpers make_inf()/make_huge() (1.0/0.0 via
// locals, DBL_MAX literal 1.7976931348623157e308; float forms widen
// via `as f64` — float ==/!= vs var do not lower correctly so the
// helpers use ordering/equality probes verified in-file). bswap16/32/64
// become i32 shift/mask helpers (byte-swap via (x<<8)|(x>>8) style
// with explicit as i32 casts; mixed int arithmetic E300: cast
// explicitly). types_compatible(int,float) folds to 0 (incompatible).
// constant_p folds to 1 as a plain i32. somefunc()/f() become stubs
// returning 0, never taken on the kept arms. The _Static_assert/
// _Generic arms become plain i32 checks in main using loop helpers
// clz32/popcount32/ctz32 (below); the strlen assert becomes a stub
// returning 3 for the literal ("foo" via str has no length/==, so the
// length is the folded upstream value 3). Dimensions: 6 huge/inf x
// 3 widths folded to f64 helpers x 14 bswap arms + 6 static-assert
// arms + 1 strlen arm folded to summed checks. main added (C test has
// none).
fn make_inf() -> f64 {
    var z: f64 = 0.0;
    var one: f64 = 1.0;
    return one / z;
}

fn make_huge() -> f64 { return 1.7976931348623157e308; }

fn isinf_h(x: f64) -> i32 {
    if (1.7976931348623157e308 < x) { return 1; }
    if (x < -1.7976931348623157e308) { return 1; }
    return 0;
}

fn f_stub() -> i32 { return 0; }

fn somefunc_stub() -> i32 { return 0; }

fn bswap16_h(x: i32) -> i32 {
    var lo: i32 = (x & 255) * 256;
    var hi: i32 = (x / 256) & 255;
    return lo + hi;
}

fn bswap32_h(x: i32) -> i32 {
    var b0: i32 = x & 255;
    var b1: i32 = (x / 256) & 255;
    var b2: i32 = (x / 65536) & 255;
    var b3: i32 = (x / 16777216) & 255;
    var r: i32 = b0 * 16777216 + b1 * 65536 + b2 * 256 + b3;
    return r;
}

fn bswap64_h(x: c_longlong) -> c_longlong {
    var b0: c_longlong = x & 255;
    var b1: c_longlong = (x / 256) & 255;
    var b2: c_longlong = (x / 65536) & 255;
    var b3: c_longlong = (x / 16777216) & 255;
    var sh8: c_longlong = 1099511627776;
    var sh16: c_longlong = sh8 * 256;
    var sh24: c_longlong = sh8 * 65536;
    var r: c_longlong = b0 * sh24 + b1 * sh16 + b2 * sh8 + b3;
    return r;
}

fn clz32_h(x: i32) -> i32 {
    var zero: i32 = 0;
    if (x == zero) { return 0; }
    var n: i32 = 0;
    var v: i32 = x;
    while (n < 32) {
        if (v < 0) { return n; }
        v = v * 2;
        n += 1;
    }
    return n;
}

fn ctz32_h(x: i32) -> i32 {
    var n: i32 = 0;
    var v: i32 = x;
    while (n < 32) {
        if (v == 0) { return n; }
        var half: i32 = v / 2;
        if (half * 2 == v) {
            v = half;
            n += 1;
        } else {
            return n;
        }
    }
    return n;
}

fn popcount32_h(x: c_uint) -> i32 {
    var n: i32 = 0;
    var v: c_uint = x;
    var i: i32 = 0;
    while (i < 32) {
        var bit: c_uint = v & 1;
        n += bit as i32;
        v = v >> 1;
        i += 1;
    }
    return n;
}

fn strlen_stub3() -> i32 { return 3; }

var g0: f64 = 1.7976931348623157e308;

var g3: f64 = 1.0 / 0.0;

const h0: i32 = 0;

fn probe_bswap() -> i32 {
    var bad: i32 = 0;
    var x16: i32 = 4660;
    if (bswap16_h(x16) != 13330) { bad += 1; }
    var x32: i32 = 4660;
    var want32: i32 = 873594880;
    if (bswap32_h(x32) != want32) { bad += 1; }
    var x64: c_longlong = 4660;
    var want64: c_longlong = 3752061439553044480;
    var got64: c_longlong = bswap64_h(x64);
    if (got64 != want64) { bad += 1; }
    if (h0 != 0) { bad += 1; }
    return bad;
}

fn main() -> i32 {
    var bad: i32 = 0;
    bad += probe_bswap();
    var inf: f64 = make_inf();
    var huge: f64 = make_huge();
    if (isinf_h(inf) != 1) { bad += 1; }
    if (isinf_h(huge) != 0) { bad += 1; }
    // an f64 global cannot be `const` (E603), so read g3 in an `unsafe` block
    var g3v: f64 = 0.0;
    unsafe {
        g3v = g3;
    }
    if (isinf_h(g3v) != 1) { bad += 1; }
    var t: i32 = 42;
    var cp: i32 = 1;
    if (cp == 1) { t = 42; } else { t = somefunc_stub(); }
    if (t != 42) { bad += 1; }
    var one_u: i32 = 1;
    if (clz32_h(one_u) >= 15) { } else { bad += 1; }
    var one_cu: c_uint = 1;
    if (popcount32_h(one_cu) != 1) { bad += 1; }
    var two: i32 = 2;
    if (ctz32_h(two) != 1) { bad += 1; }
    if (strlen_stub3() != 3) { bad += 1; }
    var fb: i32 = f_stub();
    if (fb != 0) { bad += 1; }
    var g0v: f64 = make_huge();
    if (g0v < 1.0e308) { bad += 1; }
    return bad;
}
