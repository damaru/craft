// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/ext-7.c
// tags: portable needs-cpp needs-libc c89
// c-note: dg-do compile -std=gnu89 -Wformat; the test checks the scanf
// c-note: %a allocation and %m assignment-allocation extensions with
// c-note: widths, assignment suppression, length modifiers and the
// c-note: bad combinations (%las into wchar_t **, %*l..., %md..., %ma...).
// c-note: SafeC has no format checking, so the warned-about forms
// c-note: type-check as written. #include "format.h" resolved by hand:
// c-note: only scanf is used; wchar_t is c_int. main added.
extern "C" {
    fn scanf(fmt: ptr const c_char, ...) -> c_int;
}
fn foo(sp: ptr (ptr c_char), lsp: ptr (ptr c_int), ip: ptr i32, fp: ptr f32, pp: ptr (ptr void), dp: ptr f64) -> void {
    var r0: c_int = scanf("%as", sp);
    var r1: c_int = scanf("%aS", lsp);
    var r2: c_int = scanf("%las", dp);
    var r3: c_int = scanf("%la", lsp);
    var r4: c_int = scanf("%las", lsp);
    var r5: c_int = scanf("%a[bcd]", sp);
    var r6: c_int = scanf("%la[bcd]", dp);
    var r7: c_int = scanf("%*as");
    var r8: c_int = scanf("%*aS");
    var r9: c_int = scanf("%*las");
    var r10: c_int = scanf("%*a[bcd]");
    var r11: c_int = scanf("%*la[bcd]");
    var r12: c_int = scanf("%10as", sp);
    var r13: c_int = scanf("%5aS", lsp);
    var r14: c_int = scanf("%9las", dp);
    var r15: c_int = scanf("%25a[bcd]", sp);
    var r16: c_int = scanf("%48la[bcd]", dp);
    var r17: c_int = scanf("%*10as");
    var r18: c_int = scanf("%*5aS");
    var r19: c_int = scanf("%*9las");
    var r20: c_int = scanf("%*25a[bcd]");
    var r21: c_int = scanf("%*48la[bcd]");
    var r22: c_int = scanf("%ms", sp);
    var r23: c_int = scanf("%mS", lsp);
    var r24: c_int = scanf("%mls", lsp);
    var r25: c_int = scanf("%m[bcd]", sp);
    var r26: c_int = scanf("%ml[bcd]", lsp);
    var r27: c_int = scanf("%mc", sp);
    var r28: c_int = scanf("%mlc", lsp);
    var r29: c_int = scanf("%mC", lsp);
    var r30: c_int = scanf("%*ms");
    var r31: c_int = scanf("%*mS");
    var r32: c_int = scanf("%*mls");
    var r33: c_int = scanf("%*m[bcd]");
    var r34: c_int = scanf("%*ml[bcd]");
    var r35: c_int = scanf("%*mc");
    var r36: c_int = scanf("%*mlc");
    var r37: c_int = scanf("%*mC");
    var r38: c_int = scanf("%10ms", sp);
    var r39: c_int = scanf("%5mS", lsp);
    var r40: c_int = scanf("%9mls", lsp);
    var r41: c_int = scanf("%25m[bcd]", sp);
    var r42: c_int = scanf("%41ml[bcd]", lsp);
    var r43: c_int = scanf("%131mc", sp);
    var r44: c_int = scanf("%27mlc", lsp);
    var r45: c_int = scanf("%2mC", lsp);
    var r46: c_int = scanf("%*10ms");
    var r47: c_int = scanf("%*5mS");
    var r48: c_int = scanf("%*9mls");
    var r49: c_int = scanf("%*25m[bcd]");
    var r50: c_int = scanf("%*41ml[bcd]");
    var r51: c_int = scanf("%*131mc");
    var r52: c_int = scanf("%*27mlc");
    var r53: c_int = scanf("%*2mC");
    var r54: c_int = scanf("%md", ip);
    var r55: c_int = scanf("%mi", ip);
    var r56: c_int = scanf("%mo", ip);
    var r57: c_int = scanf("%mu", ip);
    var r58: c_int = scanf("%mx", ip);
    var r59: c_int = scanf("%me", fp);
    var r60: c_int = scanf("%mf", fp);
    var r61: c_int = scanf("%mg", fp);
    var r62: c_int = scanf("%mp", pp);
    var r63: c_int = scanf("%mas", sp);
    var r64: c_int = scanf("%maS", lsp);
    var r65: c_int = scanf("%ma[bcd]", sp);
    return;
}
fn main() -> i32 {
    return 0;
}
