// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/ms_c90-strftime-1.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do compile on *-*-mingw* -std=iso9899:1990 -pedantic
// c-note: -Wformat -Wformat-y2k; checks C90 strftime formats accepted
// c-note: and 2-digit-year forms (%y, %c/%x in some locales) warn.
// c-note: SafeC has no format checking and no preprocessor, so
// c-note: #include "format.h" (USE_SYSTEM_FORMATS) is resolved by hand
// c-note: (only strftime used): struct tm becomes an empty named struct
// c-note: and const struct tm * becomes ptr const Tm. The checker does
// c-note: not validate format strings, so warned forms type-check.
// c-note: main is added (compile-only C file, no main).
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
