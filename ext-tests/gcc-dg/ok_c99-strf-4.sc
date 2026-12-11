// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/ms_c99-strftime-2.c
// tags: portable needs-cpp needs-libc c99
// c-note: dg-do compile { target *-*-mingw* } -std=iso9899:1999
// -pedantic -Wformat; the test checks rejection of the unknown
// strftime extensions %P/%k/%l/%s in pedantic C99 mode. SafeC has no
// format checking and no preprocessor, so "#define
// USE_SYSTEM_FORMATS" and #include "format.h" are resolved by hand
// (only strftime is used): struct tm becomes an empty named struct
// and const struct tm * becomes ptr const Tm (as in
// ok_c99-strftime-2.sc). The checker does not validate format
// strings, so the warned-about forms type-check as written. main is
// added (the C file is compile-only with no main).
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
