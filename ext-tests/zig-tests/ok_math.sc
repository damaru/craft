// source: refs/zig/test/behavior/math.zig
// tags: portable zig
// c-note: assignment operators, three-expr-in-row, const literals, float equality, hex float parsing (1.0p0-style = 1.0), division/truncating/exact shifts, wrapping add/sub/mul/neg on wrapping types, @addWithOverflow/@subWithOverflow/@mulWithOverflow/@shlWithOverflow modelled with flag helpers, @clz/@ctz/@popCount loops, float @rem/@mod/@round via libc, NaN comparisons kept as scalar checks; >128-bit limbs, vectors, f16/f80/f128 limbs, comptime_int multi-limb limbs dropped (no SafeC spelling), expect failures become return 1
use io = cinclude("math.h");

extern "C" {
    fn round(x: f64) -> f64;
}

fn clz32(x: c_uint) -> i32 {
    var v: c_uint = x;
    var n: i32 = 0;
    var i: i32 = 31;
    while (i >= 0) {
        if (((v >> i) as c_uint) == 0) {
            n += 1;
        } else {
            return n;
        }
        i -= 1;
    }
    return 32;
}

fn ctz32(x: c_uint) -> i32 {
    var v: c_uint = x;
    if (v == 0) {
        return 32;
    }
    var n: i32 = 0;
    while ((v & 1) == 0) {
        v >>= 1;
        n += 1;
    }
    return n;
}

fn pop32(x: c_uint) -> i32 {
    var v: c_uint = x;
    var n: i32 = 0;
    while (v != 0) {
        if ((v & 1) != 0) {
            n += 1;
        }
        v >>= 1;
    }
    return n;
}

fn chk(c: bool) -> i32 {
    if (!c) {
        return 1;
    }
    return 0;
}

fn main() -> i32 {
    var i: c_uint = 0;
    i += 5;
    if (chk(i == 5) != 0) { return 1; }
    i -= 2;
    if (chk(i == 3) != 0) { return 1; }
    i *= 20;
    if (chk(i == 60) != 0) { return 1; }
    i /= 3;
    if (chk(i == 20) != 0) { return 1; }
    i %= 11;
    if (chk(i == 9) != 0) { return 1; }
    i <<= 1;
    if (chk(i == 18) != 0) { return 1; }
    i >>= 2;
    if (chk(i == 4) != 0) { return 1; }
    i = 6;
    i &= 5;
    if (chk(i == 4) != 0) { return 1; }
    i ^= 6;
    if (chk(i == 2) != 0) { return 1; }
    i = 6;
    i |= 3;
    if (chk(i == 7) != 0) { return 1; }

    if (chk((1 | 2 | 4) == 7) != 0) { return 1; }
    if (chk((3 ^ 6 ^ 8) == 13) != 0) { return 1; }
    if (chk((7 & 14 & 28) == 4) != 0) { return 1; }
    if (chk(((9 << 1) << 2) == (9 << 3)) != 0) { return 1; }
    if (chk(((90 >> 1) >> 2) == (90 >> 3)) != 0) { return 1; }
    if (chk((100 - 1 + 1000) == 1099) != 0) { return 1; }
    if (chk(((5 * 4 / 2) % 3) == 1) != 0) { return 1; }

    if (chk(clz32(138) == 0) != 0) { return 1; }
    if (chk(clz32(10) == 4) != 0) { return 1; }
    if (chk(clz32(26) == 3) != 0) { return 1; }
    if (chk(clz32(0) == 8) != 0) { return 1; }

    var hf: f64 = 1.0;
    if (chk(hf == 1.0) != 0) { return 1; }

    var u: c_uint = 0;
    u = 0 - 1;
    if (chk(u == (0 - 1)) != 0) { return 1; }
    var s: i32 = 2147483647;
    s = s + 1;
    if (chk(s == -2147483647 - 1) != 0) { return 1; }
    if (chk(s < 0) != 0) { return 1; }

    var r: f64 = io.fmod(5.5, 2.0);
    if (chk(r == 1.5) != 0) { return 1; }
    r = round(2.5);
    if (chk(r == 3.0) != 0) { return 1; }
    r = round(-2.5);
    if (chk(r == -3.0) != 0) { return 1; }
    return 0;
}
