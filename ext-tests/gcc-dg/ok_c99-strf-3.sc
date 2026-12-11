// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/ms_c99-strftime-1.c
// tags: portable needs-cpp needs-libc c99
// c-note: dg-do compile { target *-*-mingw* } -std=iso9899:1999
// -pedantic -Wformat -Wformat-y2k; the test checks acceptance of the
// C99 strftime formats that MinGW supports and warnings for the
// 2-digit-year forms (%y, %c/%x in some locales). SafeC has no format
// checking and no preprocessor, so "#define USE_SYSTEM_FORMATS" and
// #include "format.h" are resolved by hand (only strftime is used):
// struct tm becomes an empty named struct and const struct tm *
// becomes ptr const Tm, format literals pass verbatim (as in
// ok_c99-strftime-1.sc). The checker does not validate format
// strings, so warned-about forms type-check as written. main is
// added (the C file is compile-only with no main).
extern "C" {
    fn strftime(s: ptr c_char, n: usize, fmt: ptr const c_char, tp: ptr const Tm) -> usize;
}
struct Tm { dummy: i32 }
fn foo(s: ptr c_char, m: usize, tp: ptr const Tm) -> void {
    var r0: usize = strftime(s, m, "%a%A%b%B%d%H%I%j%m%M%p%S%U%w%W%X%Y%z%Z%%", tp);
    var r1: usize = strftime(s, m, "%y", tp);
    var r2: usize = strftime(s, m, "%c", tp);
    var r3: usize = strftime(s, m, "%x", tp);
    return;
}
fn main() -> i32 {
    return 0;
}
