// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/few-1.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do compile -std=gnu89 -Wformat; calls __builtin_printf /
// c-note: __builtin_scanf with missing or wrongly-typed arguments
// c-note: (%*.*s with none, %s %i with int*, %lc with char*, ...).
// c-note: SafeC has no format checking, so the warned-about forms
// c-note: type-check as written; __builtin_printf/scanf become the
// c-note: variadic foreign printf/scanf spellings of the C99 table.
// c-note: %lf-style long double is unused here; wint_t/wchar_t do not
// c-note: appear as named types. main added (compile-only file).
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
    fn scanf(fmt: ptr const c_char, ...) -> c_int;
}
fn f(ip: ptr i32, cp: ptr c_char) -> i32 {
    var r0: c_int = printf("%*.*s");
    var r1: c_int = printf("%*.*s", ip, *cp);
    var r2: c_int = printf("%s %i", ip, ip);
    var r3: c_int = printf("%s %i", cp);
    var r4: c_int = printf("%lc");
    var r5: c_int = printf("%lc", cp);
    var r6: c_int = scanf("%s");
    var r7: c_int = scanf("%i", cp);
    var r8: c_int = scanf("%lc");
    var r9: c_int = scanf("%lc", cp);
    return 0;
}
fn main() -> i32 {
    return 0;
}
