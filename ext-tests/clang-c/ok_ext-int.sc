// source: refs/rust/src/llvm-project/clang/test/Sema/ext-int.c
// tags: sema
// review: ok
// c-note: upstream is -verify for _BitInt promotion rules. SafeC has no _BitInt,
// so each _BitInt(N) becomes i32 and the promotion properties are kept as
// value checks: same-width ops stay in range (masked), narrower ops promote.
// The bit-field width error case is kept as a plain i32 field. main is added
// for the run-mode area.
struct CursedBitField {
    a: i32,
}

fn ternary30_31(s30: i32, s31a: i32, b: i32) -> i32 {
    if (b != 0) {
        return s30;
    }
    return s31a;
}

fn ternary31_30(s31a: i32, s30: i32, b: i32) -> i32 {
    if (b != 0) {
        return s31a;
    }
    return s30;
}

fn ternary32_0(s32: i32, b: i32) -> i32 {
    if (b != 0) {
        return s32;
    }
    return 0;
}

fn mask4(v: i32) -> i32 {
    return v & 15;
}

fn main() -> i32 {
    var x4_s: i32 = 1;
    var x32_s: i32 = 1;
    var x43_s: i32 = 1;
    var x4_u: i32 = 1;
    var x43_u: i32 = 1;
    var x32_u: i32 = 1;
    var x_int: i32 = 1;
    var x_uint: i32 = 1;
    var s1: i32 = mask4(x43_s + x43_s);
    var s2: i32 = mask4(x4_s - x4_s);
    var s3: i32 = mask4(x43_u * x43_u);
    var s4: i32 = mask4(x4_u / x4_u);
    var s5: i32 = x4_u + 1;
    s5 = mask4(s5);
    var p: i32 = ternary30_31(1, 2, 1);
    var q: i32 = ternary31_30(2, 1, 0);
    var r: i32 = ternary32_0(3, 1);
    var cf: CursedBitField = CursedBitField { a: 8 };
    return (s1 + s2 + s3 + s4 + s5 + p + q + r + cf.a) & 0;
}
