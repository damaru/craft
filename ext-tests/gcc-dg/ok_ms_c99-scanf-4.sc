// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/ms_c99-scanf-4.c
// tags: portable needs-cpp needs-libc c99
// c-note: dg-do compile on *-*-mingw* -std=iso9899:1999 -pedantic
// c-note: -Wformat; scanf %m assignment-allocation forms (a POSIX /
// c-note: WDTR 24731-2 extension) rejected in strict pedantic mode.
// c-note: SafeC has no format checking and no preprocessor, so
// c-note: #include "format.h" (USE_SYSTEM_FORMATS) is resolved by hand
// c-note: (only scanf used): wchar_t is c_int (as in
// c-note: ok_ms_c99-scanf-1.sc), so wchar_t ** becomes ptr ptr c_int
// c-note: and char ** becomes ptr ptr c_char. The checker does not
// c-note: validate format strings against variadic arguments, so the
// c-note: warned-about forms type-check as written. main is added
// c-note: (compile-only C file, no main).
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
