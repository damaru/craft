// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/c99-scanf-4.c
// tags: portable needs-cpp needs-libc c99
// c-note: dg-do compile -std=iso9899:1999 -pedantic -Wformat; the test
// checks rejection of the POSIX %m assignment-allocation modifier in
// pedantic C99 mode. SafeC has no format checking and no
// preprocessor, so #include "format.h" is resolved by hand (only
// scanf is used, declared variadic in extern "C"): wchar_t is c_int
// (ok_c99-scanf-1.sc), so char **sp/wchar_t **lsp become
// ptr ptr c_char/ptr ptr c_int. The checker does not validate format
// strings against variadic arguments, so the warned-about forms
// type-check as written. main is added (compile-only, no main).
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
