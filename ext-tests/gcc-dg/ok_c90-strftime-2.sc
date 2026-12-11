// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/c90-strftime-2.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do compile -std=iso9899:1990 -pedantic -Wformat -Wformat-y2k;
// c-note: the test checks that the C99 strftime formats (%C %D %e %F %g %G
// c-note: %h %n %r %R %t %T %u %V %z and the %E/%O modifiers) are rejected
// c-note: in pedantic C90 mode. SafeC has no format checking and no
// c-note: preprocessor, so #include "format.h" is resolved by hand (only
// c-note: strftime is used): struct tm is an opaque struct with no fields
// c-note: the test names, so it becomes an empty named struct and const
// c-note: struct tm * becomes ptr const Tm. The checker does not validate
// c-note: format strings, so the warned-about forms type-check as
// c-note: written. main is added (the C file is compile-only, no main).
extern "C" {
    fn strftime(s: ptr c_char, n: usize, fmt: ptr const c_char, tp: ptr const Tm) -> usize;
}
struct Tm { dummy: i32 }
fn foo(s: ptr c_char, m: usize, tp: ptr const Tm) -> void {
    var r0: usize = strftime(s, m, "%C", tp);
    var r1: usize = strftime(s, m, "%D", tp);
    var r2: usize = strftime(s, m, "%e", tp);
    var r3: usize = strftime(s, m, "%F", tp);
    var r4: usize = strftime(s, m, "%g", tp);
    var r5: usize = strftime(s, m, "%G", tp);
    var r6: usize = strftime(s, m, "%h", tp);
    var r7: usize = strftime(s, m, "%n", tp);
    var r8: usize = strftime(s, m, "%r", tp);
    var r9: usize = strftime(s, m, "%R", tp);
    var r10: usize = strftime(s, m, "%t", tp);
    var r11: usize = strftime(s, m, "%T", tp);
    var r12: usize = strftime(s, m, "%u", tp);
    var r13: usize = strftime(s, m, "%V", tp);
    var r14: usize = strftime(s, m, "%z", tp);
    var r15: usize = strftime(s, m, "%EX", tp);
    var r16: usize = strftime(s, m, "%OW", tp);
    return;
}
fn main() -> i32 {
    return 0;
}
