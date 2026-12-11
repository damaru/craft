// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/dfp-scanf-1.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do compile -Wformat; checks scanf %H/%D/%DD decimal
// c-note: floating conversions (valid, mismatched, bad length).
// c-note: SafeC has no format checking and _Decimal* become ptr f64
// c-note: placeholders, _Decimal* * become ptr ptr f64, so the
// c-note: warned-about forms type-check as written. #include
// c-note: "format.h" resolved by hand (only scanf used). main added
// c-note: (compile-only C file, no main).
extern "C" {
    fn scanf(fmt: ptr const c_char, ...) -> c_int;
}
fn voo(x: ptr ptr f64, y: ptr ptr f64, z: ptr ptr f64, i: ptr i32, j: ptr c_uint, d: ptr f64, p: ptr ptr c_char) -> void {
    var r0: c_int = scanf("%Ha", x);
    var r1: c_int = scanf("%HA", x);
    var r2: c_int = scanf("%Hf", x);
    var r3: c_int = scanf("%HF", x);
    var r4: c_int = scanf("%He", x);
    var r5: c_int = scanf("%HE", x);
    var r6: c_int = scanf("%Hg", x);
    var r7: c_int = scanf("%HG", x);
    var r8: c_int = scanf("%Da", y);
    var r9: c_int = scanf("%DA", y);
    var r10: c_int = scanf("%Df", y);
    var r11: c_int = scanf("%DF", y);
    var r12: c_int = scanf("%De", y);
    var r13: c_int = scanf("%DE", y);
    var r14: c_int = scanf("%Dg", y);
    var r15: c_int = scanf("%DG", y);
    var r16: c_int = scanf("%DDa", z);
    var r17: c_int = scanf("%DDA", z);
    var r18: c_int = scanf("%DDf", z);
    var r19: c_int = scanf("%DDF", z);
    var r20: c_int = scanf("%DDe", z);
    var r21: c_int = scanf("%DDE", z);
    var r22: c_int = scanf("%DDg", z);
    var r23: c_int = scanf("%DDG", z);
    var r24: c_int = scanf("%DG%DDE%HF%DDe%He%HE%DF%DDF%De%DDG%HG%Df%Hg%DE%DDf%Dg%DDg%Hf\n", y, z, x, z, x, x, y, z, y, z, x, y, x, y, z, y, z, x);
    var r25: c_int = scanf("%Ha", y);
    var r26: c_int = scanf("%HA", y);
    var r27: c_int = scanf("%Hf", y);
    var r28: c_int = scanf("%HF", y);
    var r29: c_int = scanf("%He", y);
    var r30: c_int = scanf("%HE", y);
    var r31: c_int = scanf("%Hg", y);
    var r32: c_int = scanf("%HG", y);
    var r33: c_int = scanf("%Ha", z);
    var r34: c_int = scanf("%HA", z);
    var r35: c_int = scanf("%Hf", z);
    var r36: c_int = scanf("%HF", z);
    var r37: c_int = scanf("%He", z);
    var r38: c_int = scanf("%HE", z);
    var r39: c_int = scanf("%Hg", z);
    var r40: c_int = scanf("%HG", z);
    var r41: c_int = scanf("%Da", x);
    var r42: c_int = scanf("%DA", x);
    var r43: c_int = scanf("%Df", x);
    var r44: c_int = scanf("%DF", x);
    var r45: c_int = scanf("%De", x);
    var r46: c_int = scanf("%DE", x);
    var r47: c_int = scanf("%Dg", x);
    var r48: c_int = scanf("%DG", x);
    var r49: c_int = scanf("%Da", z);
    var r50: c_int = scanf("%DA", z);
    var r51: c_int = scanf("%Df", z);
    var r52: c_int = scanf("%DF", z);
    var r53: c_int = scanf("%De", z);
    var r54: c_int = scanf("%DE", z);
    var r55: c_int = scanf("%Dg", z);
    var r56: c_int = scanf("%DG", z);
    var r57: c_int = scanf("%DDa", x);
    var r58: c_int = scanf("%DDA", x);
    var r59: c_int = scanf("%DDf", x);
    var r60: c_int = scanf("%DDF", x);
    var r61: c_int = scanf("%DDe", x);
    var r62: c_int = scanf("%DDE", x);
    var r63: c_int = scanf("%DDg", x);
    var r64: c_int = scanf("%DDG", x);
    var r65: c_int = scanf("%DDa", y);
    var r66: c_int = scanf("%DDA", y);
    var r67: c_int = scanf("%DDf", y);
    var r68: c_int = scanf("%DDF", y);
    var r69: c_int = scanf("%DDe", y);
    var r70: c_int = scanf("%DDE", y);
    var r71: c_int = scanf("%DDg", y);
    var r72: c_int = scanf("%DDG", y);
    var r73: c_int = scanf("%Hd\n", i);
    var r74: c_int = scanf("%Hi\n", i);
    var r75: c_int = scanf("%Ho\n", j);
    var r76: c_int = scanf("%Hu\n", j);
    var r77: c_int = scanf("%Hx\n", j);
    var r78: c_int = scanf("%HX\n", j);
    var r79: c_int = scanf("%Ha\n", d);
    var r80: c_int = scanf("%HA\n", d);
    var r81: c_int = scanf("%Hc\n", i);
    var r82: c_int = scanf("%Hs\n", p);
    var r83: c_int = scanf("%Hp\n", p);
    var r84: c_int = scanf("%Hn\n", p);
    return;
}
fn main() -> i32 {
    return 0;
}
