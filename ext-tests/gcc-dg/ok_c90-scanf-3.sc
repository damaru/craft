// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/c90-scanf-3.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do compile -std=iso9899:1990 -pedantic -Wformat; the test
// c-note: checks that the GNU %a allocation formats for scanf are warned
// c-note: about in strict C90 mode. SafeC has no format checking and no
// c-note: preprocessor, so #include "format.h" is resolved by hand (only
// c-note: scanf is used): wchar_t is c_int (the 32-bit wide spelling of
// c-tests/ok_00220.sc), so wchar_t ** becomes ptr ptr c_int. The checker
// c-note: does not validate format strings against variadic arguments, so
// c-note: the warned-about forms type-check as written. main is added
// c-note: (the C file is compile-only with no main).
extern "C" {
    fn scanf(fmt: ptr const c_char, ...) -> c_int;
}
fn foo(sp: ptr ptr c_char, lsp: ptr ptr c_int) -> void {
    var r0: c_int = scanf("%as", sp);
    var r1: c_int = scanf("%aS", lsp);
    var r2: c_int = scanf("%a[bcd]", sp);
    return;
}
fn main() -> i32 {
    return 0;
}
