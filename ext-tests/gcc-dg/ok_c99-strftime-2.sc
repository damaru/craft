// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/c99-strftime-2.c
// tags: portable needs-cpp needs-libc c99
// c-note: dg-do compile -std=iso9899:1999 -pedantic -Wformat; the test checks
// c-note: rejection of the GNU extensions %P/%k/%l/%s, strftime width (%20Y)
// c-note: and flags (%^A) in pedantic C99 mode. SafeC has no format checking
// c-note: and no preprocessor, so #include "format.h" is resolved by hand
// c-note: (only strftime is used): struct tm becomes an empty named struct
// c-note: and const struct tm * becomes ptr const Tm (as in
// c-note: ok_c23-strftime-1.sc). The checker does not validate format
// c-note: strings, so the warned-about forms type-check as written.
// c-note: main is added (the C file is compile-only with no main).
extern "C" {
    fn strftime(s: ptr c_char, n: usize, fmt: ptr const c_char, tp: ptr const Tm) -> usize;
}
struct Tm { dummy: i32 }
fn foo(s: ptr c_char, m: usize, tp: ptr const Tm) -> void {
    var r0: usize = strftime(s, m, "%P", tp);
    var r1: usize = strftime(s, m, "%k", tp);
    var r2: usize = strftime(s, m, "%l", tp);
    var r3: usize = strftime(s, m, "%s", tp);
    var r4: usize = strftime(s, m, "%20Y", tp);
    var r5: usize = strftime(s, m, "%^A", tp);
    return;
}
fn main() -> i32 {
    return 0;
}
