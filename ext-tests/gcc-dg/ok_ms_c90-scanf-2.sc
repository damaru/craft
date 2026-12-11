// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/ms_c90-scanf-2.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do compile -std=iso9899:1990 -pedantic -Wformat; the MS
// c-note: twin of ok_c90-scanf-2.sc: checks that the C99 scanf
// c-note: length modifiers (%hh, %ll, %j, %z, %t) and conversions
// c-note: (%F, %a, %A) are rejected outside C99 mode (with %I64 in
// c-note: place of %ll here). SafeC has no format checking and no
// c-note: preprocessor, so #include "format.h" is hand-resolved:
// c-note: llong is c_longlong, intmax_t has no SafeC primitive so
// c-note: jp is ptr c_longlong, size_t is usize and ptrdiff_t is
// c-note: isize; scanf is declared variadic in extern "C". Every
// c-note: format literal goes through a str var and raw_ptr(s) as
// c-note: ptr const c_char. The checker does not validate format
// c-note: strings against variadic arguments, so the C99-only
// c-note: forms type-check as written.
extern "C" {
    fn scanf(fmt: ptr const c_char, ...) -> c_int;
}
fn foo(hhp: ptr c_schar, fp: ptr f32, llp: ptr c_longlong, jp: ptr c_longlong, zp: ptr usize, tp: ptr isize) -> void {
    var fhh: str = "%hhd";
    var fll: str = "%I64d";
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
