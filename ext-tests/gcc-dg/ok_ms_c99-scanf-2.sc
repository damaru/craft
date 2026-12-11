// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/ms_c99-scanf-2.c
// tags: portable needs-cpp needs-libc c99
// c-note: dg-do compile on *-*-mingw* -std=iso9899:1999 -pedantic
// c-note: -Wformat; scanf extensions (lengths q/L on integers,
// c-note: conversions %C/%S, $ operand numbers, flags ' and I)
// c-note: rejected in strict pedantic mode. SafeC has no format
// c-note: checking and no preprocessor, so #include "format.h"
// c-note: (USE_SYSTEM_FORMATS) is resolved by hand (only scanf used):
// c-note: wchar_t is c_int (as in ok_ms_c99-scanf-1.sc) and the
// c-note: (ssize_t *) cast on %Id is dropped to the bare pointer (as
// c-note: in ok_c99-scanf-1.sc). The checker does not validate format
// c-note: strings against variadic arguments, so warned-about forms
// c-note: type-check as written. main is added (compile-only C file).
extern "C" {
    fn scanf(fmt: ptr const c_char, ...) -> c_int;
}
fn foo(ip: ptr i32, llp: ptr c_longlong, ls: ptr c_int) -> void {
    var r0: c_int = scanf("%qd", llp);
    var r1: c_int = scanf("%Ld", llp);
    var r2: c_int = scanf("%C", ls);
    var r3: c_int = scanf("%S", ls);
    var r4: c_int = scanf("%1$d", ip);
    var r5: c_int = scanf("%'d", ip);
    var r6: c_int = scanf("%Id", ip);
    return;
}
fn main() -> i32 {
    return 0;
}
