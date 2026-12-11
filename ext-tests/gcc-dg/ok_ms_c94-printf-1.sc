// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/ms_c94-printf-1.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do compile on *-*-mingw* -std=iso9899:199409 -pedantic
// c-note: -Wformat; checks C94 wide conversions %lc/%ls accepted without
// c-note: warning. SafeC has no format checking and no preprocessor, so
// c-note: #include "format.h" (USE_SYSTEM_FORMATS) is resolved by hand
// c-note: (only printf used): wint_t is c_uint and wchar_t is c_int (the
// c-note: 32-bit wide spellings of ok_c94-printf-1.sc), so wchar_t *
// c-note: becomes ptr c_int. The checker does not validate format
// c-note: strings against variadic arguments, so the forms type-check.
// c-note: main is added (compile-only C file, no main).
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn foo(lc: c_uint, ls: ptr c_int) -> void {
    var r0: c_int = printf("%lc", lc);
    var r1: c_int = printf("%ls", ls);
    return;
}
fn main() -> i32 {
    return 0;
}
