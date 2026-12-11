// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/c90-scanf-2.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do compile -std=iso9899:1990 -pedantic -Wformat; the test checks
// c-note: that the C99 scanf length modifiers (%hh, %ll, %j, %z, %t) and
// c-note: conversions (%F, %a, %A) are rejected outside C99 mode. SafeC has
// c-note: no format checking and no preprocessor, so #include "format.h"
// c-note: is resolved by hand: format.h's llong is c_longlong, intmax_t has
// c-note: no SafeC primitive (spec/language.md lists only the c_* types and
// c-note: usize/isize), so jp is ptr c_longlong, size_t is usize and
// c-note: ptrdiff_t is isize; scanf is declared variadic in extern "C".
// c-note: Every format literal goes through a str var and
// c-note: raw_ptr(s) as ptr const c_char. The checker does not validate
// c-note: format strings against the variadic arguments, so the C99-only
// c-note: forms type-check as written.
extern "C" {
    fn scanf(fmt: ptr const c_char, ...) -> c_int;
}
fn foo(hhp: ptr c_schar, fp: ptr f32, llp: ptr c_longlong, jp: ptr c_longlong, zp: ptr usize, tp: ptr isize) -> void {
    var fhh: str = "%hhd";
    var fll: str = "%lld";
    var fj: str = "%jd";
    var fz: str = "%zu";
    var ft: str = "%td";
    var fF: str = "%F";
    var fa: str = "%a";
    var fA: str = "%A";
    var r1: c_int = scanf(raw_ptr(fhh) as ptr const c_char, hhp);
    var r2: c_int = scanf(raw_ptr(fll) as ptr const c_char, llp);
    var r3: c_int = scanf(raw_ptr(fj) as ptr const c_char, jp);
    var r4: c_int = scanf(raw_ptr(fz) as ptr const c_char, zp);
    var r5: c_int = scanf(raw_ptr(ft) as ptr const c_char, tp);
    var r6: c_int = scanf(raw_ptr(fF) as ptr const c_char, fp);
    var r7: c_int = scanf(raw_ptr(fa) as ptr const c_char, fp);
    var r8: c_int = scanf(raw_ptr(fA) as ptr const c_char, fp);
    return;
}
fn main() -> i32 {
    return 0;
}
