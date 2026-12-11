// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/c99-scanf-2.c
// tags: portable needs-cpp needs-libc c99
// c-note: dg-do compile -std=iso9899:1999 -pedantic -Wformat; the test
// checks rejection of the %q/%L length modifiers, the %C/%S
// conversions, the %1$ operand-number form, and the glibc ' / I flags.
// SafeC has no format checking and no preprocessor, so #include
// "format.h" is resolved by hand (only scanf is used, declared
// variadic in extern "C"): wchar_t is c_int (ok_c99-scanf-1.sc), so
// wchar_t *ls becomes ptr c_int. The checker does not validate
// format strings against variadic arguments, so the warned-about
// forms type-check as written. main is added (compile-only, no main).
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
