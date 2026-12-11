// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/ms-warnI64-1.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do compile -std=iso9899:1990 -pedantic -Wformat
// c-note: -Wno-long-long (target mingw only); every call carries a
// c-note: dg-warning about the MS %I64 length modifier in C90 mode.
// c-note: SafeC has no format checking, so the %I64 forms type-check
// c-note: as written. #include "format.h" is hand-resolved: printf
// c-note: and scanf are declared variadic, long long ->
// c-note: c_longlong, unsigned long long -> c_ulonglong.
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
    fn scanf(fmt: ptr const c_char, ...) -> c_int;
}
fn foo(ll: c_longlong, ull: c_ulonglong, lln: ptr c_longlong, llp: ptr c_longlong, ullp: ptr c_ulonglong) -> void {
    var r1: c_int = printf("%I64d", ll);
    var r2: c_int = printf("%I64i", ll);
    var r3: c_int = printf("%I64o", ull);
    var r4: c_int = printf("%I64u", ull);
    var r5: c_int = printf("%I64x", ull);
    var r6: c_int = printf("%I64X", ull);
    var r7: c_int = printf("%I64n", lln);
    var r8: c_int = scanf("%I64d", llp);
    var r9: c_int = scanf("%I64i", llp);
    var r10: c_int = scanf("%I64o", ullp);
    var r11: c_int = scanf("%I64u", ullp);
    var r12: c_int = scanf("%I64x", ullp);
    var r13: c_int = scanf("%I64X", ullp);
    var r14: c_int = scanf("%I64n", llp);
    return;
}
fn main() -> i32 {
    return 0;
}
