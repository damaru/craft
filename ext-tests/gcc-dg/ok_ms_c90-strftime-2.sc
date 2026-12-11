// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/ms_c90-strftime-2.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do compile on *-*-mingw* -std=iso9899:1990 -pedantic
// c-note: -Wformat -Wformat-y2k; rejection of C99 strftime formats in
// c-note: pedantic C90 mode. SafeC has no format checking and no
// c-note: preprocessor, so #include "format.h" (USE_SYSTEM_FORMATS) is
// c-note: resolved by hand (only strftime used): struct tm becomes an
// c-note: empty named struct and const struct tm * becomes ptr const Tm
// c-note: (as in ok_ms_c90-strftime-1.sc). The checker does not validate
// c-note: format strings, so the warned-about forms type-check as written.
// c-note: main is added (compile-only C file, no main).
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
    return;
}
fn main() -> i32 {
    return 0;
}
