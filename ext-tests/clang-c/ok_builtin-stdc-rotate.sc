// source: refs/rust/src/llvm-project/clang/test/Sema/builtin-stdc-rotate.c
// tags: sema
// review: ok
// c-note: upstream is a 209-line -verify file of _Static_asserts over
// __builtin_stdc_rotate_left/right at widths 8/16/32/64, _BitInt(37/128/
// 13/17/65/7/9/31/61/127/1) and __int128, including negative and huge
// shift counts and zero counts, plus error sections (wrong arity, float
// second argument, signed first argument). SafeC has no _BitInt,
// __int128, or stdc builtins, and c_uint literals above the compiler's
// small limit are E313, so each rotate becomes a helper on c_ulonglong
// taking an explicit width: the value is masked to the width, the count
// is reduced modulo the width in C99 style (negative counts wrap by
// adding the width), and the rotation is done with shifts on the masked
// 64-bit value. main() checks the value assertions from the first,
// modulo/negative and typed-variant sections at widths 8/16/32/64.
// Error sections are dropped: an ok_ test must check clean and the
// helpers take unsigned integers by construction. main is added for
// run mode; the C test is -fsyntax-only.
fn mask_w(v: c_ulonglong, w: i32) -> c_ulonglong {
    var m: c_ulonglong = 0;
    if (w == 64) { return v; }
    var i: i32 = 0;
    while (i < w) {
        m = (m << 1) | 1;
        i += 1;
    }
    return v & m;
}

fn norm(n: i32, w: i32) -> i32 {
    var r: i32 = n % w;
    if (r < 0) { r += w; }
    return r;
}

fn rol(v: c_ulonglong, n: i32, w: i32) -> c_ulonglong {
    var x: c_ulonglong = mask_w(v, w);
    var k: i32 = norm(n, w);
    if (k == 0) { return x; }
    var a: c_ulonglong = x << k;
    var b: c_ulonglong = x >> (w - k);
    return mask_w(a | b, w);
}

fn ror(v: c_ulonglong, n: i32, w: i32) -> c_ulonglong {
    var x: c_ulonglong = mask_w(v, w);
    var k: i32 = norm(n, w);
    if (k == 0) { return x; }
    var a: c_ulonglong = x >> k;
    var b: c_ulonglong = x << (w - k);
    return mask_w(a | b, w);
}

fn main() -> i32 {
    var bad: i32 = 0;
    var all: c_ulonglong = 18446744073709551615;
    if (rol(177, 3, 8) != 141) { bad += 1; }
    if (ror(177, 3, 8) != 54) { bad += 1; }
    if (rol(4660, 4, 16) != 9025) { bad += 1; }
    if (ror(4660, 4, 16) != 16675) { bad += 1; }
    if (rol(305419896, 8, 32) != 878082066) { bad += 1; }
    if (ror(305419896, 8, 32) != 2014458966) { bad += 1; }
    if (rol(1311768465173148928, 16, 64) != 6230750100977619508) { bad += 1; }
    if (ror(1311768465173148928, 16, 64) != 8430758518435877428) { bad += 1; }
    if (rol(1, 63, 64) != 9223372036854775808) { bad += 1; }
    if (ror(9223372036854775808, 63, 64) != 1) { bad += 1; }
    if (rol(128, 1, 8) != 1) { bad += 1; }
    if (rol(128, 9, 8) != 1) { bad += 1; }
    if (ror(128, 1, 8) != 64) { bad += 1; }
    if (rol(2147483648, 1, 32) != 1) { bad += 1; }
    if (ror(1, 1, 32) != 2147483648) { bad += 1; }
    if (ror(32768, 1, 16) != 16384) { bad += 1; }
    if (rol(32768, 1, 16) != 1) { bad += 1; }
    if (rol(171, 0, 8) != 171) { bad += 1; }
    if (ror(171, 0, 8) != 171) { bad += 1; }
    if (rol(4660, 0, 16) != 4660) { bad += 1; }
    if (rol(0, 15, 32) != 0) { bad += 1; }
    if (ror(0, 7, 32) != 0) { bad += 1; }
    if (rol(255, 3, 8) != 255) { bad += 1; }
    if (ror(all, 7, 64) != all) { bad += 1; }
    if (rol(171, 8, 8) != 171) { bad += 1; }
    if (rol(305419896, 32, 32) != 305419896) { bad += 1; }
    if (rol(177, 11, 8) != rol(177, 3, 8)) { bad += 1; }
    if (ror(177, 11, 8) != ror(177, 3, 8)) { bad += 1; }
    if (rol(4660, 20, 16) != rol(4660, 4, 16)) { bad += 1; }
    if (ror(4660, 20, 16) != ror(4660, 4, 16)) { bad += 1; }
    if (rol(305419896, 40, 32) != rol(305419896, 8, 32)) { bad += 1; }
    if (ror(305419896, 40, 32) != ror(305419896, 8, 32)) { bad += 1; }
    if (rol(128, 0 - 1, 8) != rol(128, 7, 8)) { bad += 1; }
    if (ror(32768, 0 - 1, 16) != ror(32768, 15, 16)) { bad += 1; }
    if (rol(2147483648, 0 - 5, 32) != rol(2147483648, 27, 32)) { bad += 1; }
    if (rol(171, 0 - 8, 8) != 171) { bad += 1; }
    if (rol(305419896, 0 - 32, 32) != 305419896) { bad += 1; }
    if (rol(171, 0 - 9, 8) != rol(171, 7, 8)) { bad += 1; }
    if (rol(171, 0 - 17, 8) != rol(171, 7, 8)) { bad += 1; }
    if (rol(171, 1000000, 8) != rol(171, 0, 8)) { bad += 1; }
    if (ror(4660, 2147483647, 16) != ror(4660, 15, 16)) { bad += 1; }
    if (rol(1, 1, 8) == 0) { bad += 1; }
    if (ror(1, 1, 8) != 128) { bad += 1; }
    if (rol(255, 1073741824, 8) != 255) { bad += 1; }
    if (ror(65535, 0 - 1073741824, 16) != 65535) { bad += 1; }
    return bad;
}
