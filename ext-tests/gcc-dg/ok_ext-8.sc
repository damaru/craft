// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/ext-8.c
// tags: portable needs-cpp needs-libc c99
// c-note: dg-do compile -std=gnu99 -Wformat; the test checks the scanf
// c-note: %m assignment-allocation modifier with widths, assignment
// c-note: suppression and length modifiers, plus the bad %md-style
// c-note: uses. SafeC has no format checking, so the warned-about
// c-note: forms type-check as written. #include "format.h" resolved
// c-note: by hand: only scanf is used; wchar_t is c_int. main added
// c-note: (compile-only C file, no main).
extern "C" {
    fn scanf(fmt: ptr const c_char, ...) -> c_int;
}
fn foo(sp: ptr (ptr c_char), lsp: ptr (ptr c_int), ip: ptr i32, fp: ptr f32, pp: ptr (ptr void)) -> void {
    var r0: c_int = scanf("%ms", sp);
    var r1: c_int = scanf("%mS", lsp);
    var r2: c_int = scanf("%mls", lsp);
    var r3: c_int = scanf("%m[bcd]", sp);
    var r4: c_int = scanf("%ml[bcd]", lsp);
    var r5: c_int = scanf("%mc", sp);
    var r6: c_int = scanf("%mlc", lsp);
    var r7: c_int = scanf("%mC", lsp);
    var r8: c_int = scanf("%*ms");
    var r9: c_int = scanf("%*mS");
    var r10: c_int = scanf("%*mls");
    var r11: c_int = scanf("%*m[bcd]");
    var r12: c_int = scanf("%*ml[bcd]");
    var r13: c_int = scanf("%*mc");
    var r14: c_int = scanf("%*mlc");
    var r15: c_int = scanf("%*mC");
    var r16: c_int = scanf("%10ms", sp);
    var r17: c_int = scanf("%5mS", lsp);
    var r18: c_int = scanf("%9mls", lsp);
    var r19: c_int = scanf("%25m[bcd]", sp);
    var r20: c_int = scanf("%41ml[bcd]", lsp);
    var r21: c_int = scanf("%131mc", sp);
    var r22: c_int = scanf("%27mlc", lsp);
    var r23: c_int = scanf("%2mC", lsp);
    var r24: c_int = scanf("%*10ms");
    var r25: c_int = scanf("%*5mS");
    var r26: c_int = scanf("%*9mls");
    var r27: c_int = scanf("%*25m[bcd]");
    var r28: c_int = scanf("%*41ml[bcd]");
    var r29: c_int = scanf("%*131mc");
    var r30: c_int = scanf("%*27mlc");
    var r31: c_int = scanf("%*2mC");
    var r32: c_int = scanf("%md", ip);
    var r33: c_int = scanf("%mi", ip);
    var r34: c_int = scanf("%mo", ip);
    var r35: c_int = scanf("%mu", ip);
    var r36: c_int = scanf("%mx", ip);
    var r37: c_int = scanf("%ma", fp);
    var r38: c_int = scanf("%mA", fp);
    var r39: c_int = scanf("%me", fp);
    var r40: c_int = scanf("%mf", fp);
    var r41: c_int = scanf("%mg", fp);
    var r42: c_int = scanf("%mp", pp);
    return;
}
fn main() -> i32 {
    return 0;
}
