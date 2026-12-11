// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/c90-scanf-5.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do compile -std=iso9899:1990 -pedantic -Wformat; the test
// c-note: checks that the POSIX %m allocation modifier for scanf is
// c-note: warned about in strict C90 mode. SafeC has no format checking
// c-note: and no preprocessor, so #include "format.h" is resolved by
// c-note: hand (only scanf is used): wchar_t is c_int (the 32-bit wide
// c-note: spelling of c-tests/ok_00220.sc), so wchar_t ** becomes
// c-note: ptr ptr c_int. The checker does not validate format strings
// c-note: against variadic arguments, so the warned-about forms
// c-note: type-check as written. main is added (compile-only, no main).
extern "C" {
    fn scanf(fmt: ptr const c_char, ...) -> c_int;
}
fn foo(sp: ptr ptr c_char, lsp: ptr ptr c_int) -> void {
    var r0: c_int = scanf("%ms", sp);
    var r1: c_int = scanf("%mS", lsp);
    var r2: c_int = scanf("%mls", lsp);
    var r3: c_int = scanf("%m[bcd]", sp);
    var r4: c_int = scanf("%ml[bcd]", lsp);
    return;
}
fn main() -> i32 {
    return 0;
}
