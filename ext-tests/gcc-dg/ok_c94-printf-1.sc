// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/c94-printf-1.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do compile -std=iso9899:199409 -pedantic -Wformat; the test
// c-note: checks that the C94 wide conversions %lc and %ls are accepted
// c-note: without warning. SafeC has no format checking and no
// c-note: preprocessor, so #include "format.h" is resolved by hand (only
// c-note: printf is used): wint_t is c_uint and wchar_t is c_int (the
// c-note: 32-bit wide spellings of c-tests/ok_00220.sc), so wchar_t *
// c-note: becomes ptr c_int. The checker does not validate format
// c-note: strings against variadic arguments, so the forms type-check
// c-note: as written. main is added (compile-only C file, no main).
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
