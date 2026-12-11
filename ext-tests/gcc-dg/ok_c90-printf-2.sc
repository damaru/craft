// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/c90-printf-2.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do compile -std=iso9899:1990 -pedantic -Wformat; the test
// c-note: checks that the C99-only printf features (%hh, %ll, %j, %z, %t
// c-note: length modifiers and the %F/%a/%A conversions) are rejected in
// c-note: C90 mode. SafeC has no format checking and no preprocessor, so
// c-note: #include "format.h" is resolved by hand (only printf is used):
// c-note: llong becomes c_longlong, intmax_t has no SafeC primitive (only
// c-note: the c_* types and usize/isize exist) so j is c_longlong,
// c-note: size_t becomes usize and ptrdiff_t becomes isize (the c99.sc
// c-note: spellings). printf is declared variadic in extern "C" and the
// c-note: format literals stay inline, as in ok_asm_fprintf-1.sc. The
// c-note: checker does not validate format strings against variadic
// c-note: arguments, so the C99 forms type-check as written.
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
type llong = c_longlong;
fn foo(i: i32, d: f64, ll: llong, j: c_longlong, z: usize, t: isize) -> void {
    var r0: c_int = printf("%hhd", i);
    var r1: c_int = printf("%lld", ll);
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
