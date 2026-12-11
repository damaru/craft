// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/ms_c99-printf-2.c
// tags: portable needs-cpp needs-libc c99
// c-note: dg-do compile on *-*-mingw* -std=iso9899:1999 -pedantic
// c-note: -Wformat; extensions (lengths q/L/Z on integers, conversions
// c-note: %m/%C/%S, flag ', $ operand numbers, %I modifier) rejected in
// c-note: strict pedantic mode. SafeC has no format checking and no
// c-note: preprocessor, so #include "format.h" (USE_SYSTEM_FORMATS) is
// c-note: resolved by hand (only printf used): wint_t is c_uint,
// c-note: wchar_t is c_int (as in ok_ms_c99-printf-1.sc). The checker
// c-note: does not validate format strings against variadic arguments,
// c-note: so the warned-about forms type-check as written (%m takes no
// c-note: argument, as in C). main is added (compile-only C file).
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn foo(i: i32, ll: c_longlong, z: usize, lc: c_uint, ls: ptr c_int) -> void {
    var r0: c_int = printf("%qd", ll);
    var r1: c_int = printf("%Ld", ll);
    var r2: c_int = printf("%Zd", z);
    var r3: c_int = printf("%m");
    var r4: c_int = printf("%C", lc);
    var r5: c_int = printf("%S", ls);
    var r6: c_int = printf("%'d", i);
    var r7: c_int = printf("%1$d", i);
    var r8: c_int = printf("%Ix", z);
    return;
}
fn main() -> i32 {
    return 0;
}
