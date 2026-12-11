// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/ms_c90-printf-2.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do compile -std=iso9899:1990 -pedantic -Wformat; the MS
// c-note: twin of ok_c90-printf-2.sc: checks that C99-only printf
// c-note: features (%hh, %ll, %j, %z, %t length modifiers and the
// c-note: %F/%a/%A conversions) are rejected in C90 mode (with %I64
// c-note: in place of %ll here). SafeC has no format checking and
// c-note: no preprocessor, so #include "format.h" is hand-resolved
// c-note: (only printf is used): llong -> c_longlong, intmax_t has
// c-note: no SafeC primitive so j is c_longlong, size_t -> usize,
// c-note: ptrdiff_t -> isize. printf is declared variadic and the
// c-note: format literals stay inline. The checker does not
// c-note: validate format strings against variadic arguments, so
// c-note: the C99 forms type-check as written.
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
type llong = c_longlong;
fn foo(i: i32, d: f64, ll: llong, j: c_longlong, z: usize, t: isize) -> void {
    var r0: c_int = printf("%hhd", i);
    var r1: c_int = printf("%I64d", ll);
    var r2: c_int = printf("%jd", j);
    var r3: c_int = printf("%zu", z);
    var r4: c_int = printf("%td", t);
    var r5: c_int = printf("%F", d);
    var r6: c_int = printf("%a", d);
    var r7: c_int = printf("%A", d);
    return;
}
fn main() -> i32 {
    return 0;
}
