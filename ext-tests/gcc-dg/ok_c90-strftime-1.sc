// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/c90-strftime-1.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do compile -std=iso9899:1990 -pedantic -Wformat -Wformat-y2k;
// c-note: the test checks that the C90 strftime formats are accepted and
// c-note: the 2-digit-year forms (%y, and %c/%x in some locales) warn.
// c-note: SafeC has no format checking and no preprocessor, so
// c-note: #include "format.h" is resolved by hand (only strftime is
// c-note: used): struct tm is an opaque struct with no fields the test
// c-note: names, so it becomes an empty named struct and const struct tm *
// c-note: becomes ptr const Tm. The checker does not validate format
// c-note: strings, so the warned-about forms type-check as written.
// c-note: main is added (the C file is compile-only with no main).
extern "C" {
    fn strftime(s: ptr c_char, n: usize, fmt: ptr const c_char, tp: ptr const Tm) -> usize;
}
struct Tm { dummy: i32 }
fn foo(s: ptr c_char, m: usize, tp: ptr const Tm) -> void {
    var r0: usize = strftime(s, m, "%a%A%b%B%d%H%I%j%m%M%p%S%U%w%W%X%Y%Z%%", tp);
    var r1: usize = strftime(s, m, "%y", tp);
    var r2: usize = strftime(s, m, "%c", tp);
    var r3: usize = strftime(s, m, "%x", tp);
    return;
}
fn main() -> i32 {
    return 0;
}
