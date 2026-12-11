// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/c94-scanf-1.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do compile -std=iso9899:199409 -pedantic -Wformat; the test
// c-note: checks that the C94 wide scanf conversions %lc, %ls and %l[]
// c-note: are accepted without warning. SafeC has no format checking and
// c-note: no preprocessor, so #include "format.h" is resolved by hand
// c-note: (only scanf is used): wchar_t is c_int (the 32-bit wide
// c-note: spelling of c-tests/ok_00220.sc), so wchar_t * becomes
// c-note: ptr c_int. The checker does not validate format strings
// c-note: against variadic arguments, so the form type-checks as
// c-note: written. main is added (compile-only C file, no main).
extern "C" {
    fn scanf(fmt: ptr const c_char, ...) -> c_int;
}
fn foo(ls: ptr c_int) -> void {
    var r0: c_int = scanf("%lc%ls%l[abc]", ls, ls, ls);
    return;
}
fn main() -> i32 {
    return 0;
}
