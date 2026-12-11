// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/ms_c90-scanf-3.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do compile -std=iso9899:1990 -pedantic -Wformat; the MS
// c-note: twin of ok_c90-scanf-3.sc: checks that the GNU %a
// c-note: allocation formats for scanf are warned about in strict
// c-note: C90 mode. SafeC has no format checking and no
// c-note: preprocessor, so #include "format.h" is hand-resolved
// c-note: (only scanf is used): wchar_t is c_int (the 32-bit wide
// c-note: spelling of c-tests/ok_00220.sc), so wchar_t ** becomes
// c-note: ptr ptr c_int. The checker does not validate format
// c-note: strings against variadic arguments, so the warned-about
// c-note: forms type-check as written. main is added (the C file
// c-note: is compile-only with no main).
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
