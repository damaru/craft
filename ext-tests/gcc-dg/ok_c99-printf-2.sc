// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/c99-printf-2.c
// tags: portable needs-cpp needs-libc c99
// c-note: dg-do compile -std=iso9899:1999 -pedantic -Wformat; the test
// c-note: checks rejection of the q/Z/L integer length extensions, the
// c-note: C/S/m conversion specifiers, the ' flag, $ operand numbers
// c-note: and the I flag. SafeC has no format checking and no
// c-note: preprocessor, so #include "format.h" is resolved by hand
// c-note: (only printf is used): wint_t is c_uint and wchar_t is c_int
// c-note: (the 32-bit wide spellings of c-tests/ok_00220.sc), so
// c-note: wchar_t * becomes ptr c_int. The checker does not validate
// c-note: format strings against variadic arguments, so the rejected
// c-note: forms type-check as written. main is added (no C main).
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn foo(i: i32, ll: c_longlong, z: usize, lc: c_uint, ls: ptr c_int) -> void {
    var r0: c_int = printf("%qd", ll);
    var r1: c_int = printf("%Ld", ll);
    var r2: c_int = printf("%Zd", z);
    var r3: c_int = printf("%m");
    var r4: c_int = printf("%C", lc);
    var r5: c_int = printf("%S", ls);
    var r6: c_int = printf("%'d", i);
    var r7: c_int = printf("%1$d", i);
    var r8: c_int = printf("%Id", i);
    return;
}
fn main() -> i32 {
    return 0;
}
