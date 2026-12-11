// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/ms_c99-strftime-2.c
// tags: portable needs-cpp needs-libc c99
// c-note: dg-do compile on *-*-mingw* -std=iso9899:1999 -pedantic
// c-note: -Wformat; rejection of the strftime extensions %P/%k/%l/%s in
// c-note: pedantic mode. SafeC has no format checking and no
// c-note: preprocessor, so #include "format.h" (USE_SYSTEM_FORMATS) is
// c-note: resolved by hand (only strftime used): struct tm becomes an
// c-note: empty named struct and const struct tm * becomes ptr const Tm
// c-note: (as in ok_ms_c99-strftime-1.sc). The checker does not validate
// c-note: format strings, so the warned-about forms type-check as written.
// c-note: main is added (compile-only C file, no main).
extern "C" {
    fn strftime(s: ptr c_char, n: usize, fmt: ptr const c_char, tp: ptr const Tm) -> usize;
}
struct Tm { dummy: i32 }
fn foo(s: ptr c_char, m: usize, tp: ptr const Tm) -> void {
    var r0: usize = strftime(s, m, "%P", tp);
    var r1: usize = strftime(s, m, "%k", tp);
    var r2: usize = strftime(s, m, "%l", tp);
    var r3: usize = strftime(s, m, "%s", tp);
    return;
}
fn main() -> i32 {
    return 0;
}
