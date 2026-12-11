// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/dfp-printf-1.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do compile -Wformat; checks printf %H/%D/%DD decimal
// c-note: floating conversions (valid, mismatched, bad length, flags).
// c-note: SafeC has no format checking and _Decimal* become ptr f64
// c-note: placeholders, so warned-about forms type-check as written.
// c-note: main added (compile-only C file, no main).
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn foo(x: ptr f64, y: ptr f64, z: ptr f64, i: i32, j: c_uint, d: f64, p: ptr c_char) -> void {
    var r0: c_int = printf("%Ha\n", x);
    var r1: c_int = printf("%HA\n", x);
    var r2: c_int = printf("%Hf\n", x);
    var r3: c_int = printf("%HF\n", x);
    var r4: c_int = printf("%He\n", x);
    var r5: c_int = printf("%HE\n", x);
    var r6: c_int = printf("%Hg\n", x);
    var r7: c_int = printf("%HG\n", x);
    var r8: c_int = printf("%Da\n", y);
    var r9: c_int = printf("%DA\n", y);
    var r10: c_int = printf("%Df\n", y);
    var r11: c_int = printf("%DF\n", y);
    var r12: c_int = printf("%De\n", y);
    var r13: c_int = printf("%DE\n", y);
    var r14: c_int = printf("%Dg\n", y);
    var r15: c_int = printf("%DG\n", y);
    var r16: c_int = printf("%DDa\n", z);
    var r17: c_int = printf("%DDA\n", z);
    var r18: c_int = printf("%DDf\n", z);
    var r19: c_int = printf("%DDF\n", z);
    var r20: c_int = printf("%DDe\n", z);
    var r21: c_int = printf("%DDE\n", z);
    var r22: c_int = printf("%DDg\n", z);
    var r23: c_int = printf("%DDG\n", z);
    var r24: c_int = printf("%DG%DDE%HF%DDe%He%HE%DF%DDF%De%DDG%HG%Df%Hg%DE%DDf%Dg%DDg%Hf\n", y, z, x, z, x, x, y, z, y, z, x, y, x, y, z, y, z, x);
    var r25: c_int = printf("%Ha\n", y);
    var r26: c_int = printf("%HA\n", y);
    var r27: c_int = printf("%Hf\n", y);
    var r28: c_int = printf("%HF\n", y);
    var r29: c_int = printf("%He\n", y);
    var r30: c_int = printf("%HE\n", y);
    var r31: c_int = printf("%Hg\n", y);
    var r32: c_int = printf("%HG\n", y);
    var r33: c_int = printf("%Ha\n", z);
    var r34: c_int = printf("%HA\n", z);
    var r35: c_int = printf("%Hf\n", z);
    var r36: c_int = printf("%HF\n", z);
    var r37: c_int = printf("%He\n", z);
    var r38: c_int = printf("%HE\n", z);
    var r39: c_int = printf("%Hg\n", z);
    var r40: c_int = printf("%HG\n", z);
    var r41: c_int = printf("%Da\n", x);
    var r42: c_int = printf("%DA\n", x);
    var r43: c_int = printf("%Df\n", x);
    var r44: c_int = printf("%DF\n", x);
    var r45: c_int = printf("%De\n", x);
    var r46: c_int = printf("%DE\n", x);
    var r47: c_int = printf("%Dg\n", x);
    var r48: c_int = printf("%DG\n", x);
    var r49: c_int = printf("%Da\n", z);
    var r50: c_int = printf("%DA\n", z);
    var r51: c_int = printf("%Df\n", z);
    var r52: c_int = printf("%DF\n", z);
    var r53: c_int = printf("%De\n", z);
    var r54: c_int = printf("%DE\n", z);
    var r55: c_int = printf("%Dg\n", z);
    var r56: c_int = printf("%DG\n", z);
    var r57: c_int = printf("%DDa\n", x);
    var r58: c_int = printf("%DDA\n", x);
    var r59: c_int = printf("%DDf\n", x);
    var r60: c_int = printf("%DDF\n", x);
    var r61: c_int = printf("%DDe\n", x);
    var r62: c_int = printf("%DDE\n", x);
    var r63: c_int = printf("%DDg\n", x);
    var r64: c_int = printf("%DDG\n", x);
    var r65: c_int = printf("%DDa\n", y);
    var r66: c_int = printf("%DDA\n", y);
    var r67: c_int = printf("%DDf\n", y);
    var r68: c_int = printf("%DDF\n", y);
    var r69: c_int = printf("%DDe\n", y);
    var r70: c_int = printf("%DDE\n", y);
    var r71: c_int = printf("%DDg\n", y);
    var r72: c_int = printf("%DDG\n", y);
    var r73: c_int = printf("%Hd\n", i);
    var r74: c_int = printf("%Hi\n", i);
    var r75: c_int = printf("%Ho\n", j);
    var r76: c_int = printf("%Hu\n", j);
    var r77: c_int = printf("%Hx\n", j);
    var r78: c_int = printf("%HX\n", j);
    var r79: c_int = printf("%Ha\n", d);
    var r80: c_int = printf("%HA\n", d);
    var r81: c_int = printf("%Hc\n", i);
    var r82: c_int = printf("%Hs\n", p);
    var r83: c_int = printf("%Hp\n", p);
    var r84: c_int = printf("%Hn\n", p);
    var r85: c_int = printf("%-Ha\n", x);
    var r86: c_int = printf("%+HA\n", x);
    var r87: c_int = printf("%-Hf\n", x);
    var r88: c_int = printf("%+HF\n", x);
    var r89: c_int = printf("% He\n", x);
    var r90: c_int = printf("%#HE\n", x);
    var r91: c_int = printf("%0Hg\n", x);
    var r92: c_int = printf("%#0HG\n", x);
    var r93: c_int = printf("%0#Da\n", y);
    var r94: c_int = printf("%0DA\n", y);
    var r95: c_int = printf("%0#Df\n", y);
    var r96: c_int = printf("%0DF\n", y);
    var r97: c_int = printf("%#De\n", y);
    var r98: c_int = printf("%-#DE\n", y);
    var r99: c_int = printf("%-#0Dg\n", y);
    var r100: c_int = printf("%0+ DG\n", y);
    var r101: c_int = printf("%DDa\n", z);
    var r102: c_int = printf("%0DDA\n", z);
    var r103: c_int = printf("%DDf\n", z);
    var r104: c_int = printf("%0DDF\n", z);
    var r105: c_int = printf("%#0DDe\n", z);
    var r106: c_int = printf("%+DDE\n", z);
    var r107: c_int = printf("%0-#DDg\n", z);
    var r108: c_int = printf("% DDG\n", z);
    return;
}
fn main() -> i32 {
    return 0;
}
