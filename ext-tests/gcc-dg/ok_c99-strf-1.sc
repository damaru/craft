// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/strfmon-1.c
// tags: portable needs-cpp needs-libc c99
// c-note: dg-do compile -std=gnu99 -Wformat; the test checks acceptance
// of the valid strfmon formats (including the %L length extension) and
// dg-warnings for wrong types, +%(/+ together, empty precisions, and
// bogus %%/empty/trailing forms. SafeC has no format checking and no
// preprocessor, so #include "format.h" is resolved by hand (only
// strfmon is used, declared variadic in extern "C"; format.h declares
// it as ssize_t strfmon(char*, size_t, const char*, ...) so the return
// is isize). double d stays f64; long double ld has no SafeC type and
// becomes an f64 placeholder (as the _Decimal parameters in
// ok_c11-dfp-scanf-1.sc); the checker does not validate variadic
// arguments against the format, so the warned-about forms type-check
// as written. The NULL-format call binds null in a var first. main is
// added (the C file is compile-only with no main).
extern "C" {
    fn strfmon(s: ptr c_char, m: usize, fmt: ptr const c_char, ...) -> isize;
}
fn foo(s: ptr c_char, m: usize, d: f64, ld: f64) -> void {
    var nullfmt: ptr const c_char = null;
    var r0: isize = strfmon(s, m, "%n", d);
    var r1: isize = strfmon(s, m, "%11n", d);
    var r2: isize = strfmon(s, m, "%#5n", d);
    var r3: isize = strfmon(s, m, "%=*#5n", d);
    var r4: isize = strfmon(s, m, "%=0#5n", d);
    var r5: isize = strfmon(s, m, "%^#5n", d);
    var r6: isize = strfmon(s, m, "%^#5.0n", d);
    var r7: isize = strfmon(s, m, "%^#5.4n", d);
    var r8: isize = strfmon(s, m, "%(#5n", d);
    var r9: isize = strfmon(s, m, "%!(#5n", d);
    var r10: isize = strfmon(s, m, "%-14#5.4n", d);
    var r11: isize = strfmon(s, m, "%14#5.4n", d);
    var r12: isize = strfmon(s, m, "abc%-11ndef%==i%%", d, d);
    var r13: isize = strfmon(s, m, "%%abc%-11ndef%==Li%=%i", d, ld, d);
    var r14: isize = strfmon(s, m, "%Li", ld);
    var r15: isize = strfmon(s, m, "%11Li", ld);
    var r16: isize = strfmon(s, m, "%#5Li", ld);
    var r17: isize = strfmon(s, m, "%=*#5Li", ld);
    var r18: isize = strfmon(s, m, "%=0#5Li", ld);
    var r19: isize = strfmon(s, m, "%^#5Li", ld);
    var r20: isize = strfmon(s, m, "%^#5.0Li", ld);
    var r21: isize = strfmon(s, m, "%^#5.4Li", ld);
    var r22: isize = strfmon(s, m, "%(#5Li", ld);
    var r23: isize = strfmon(s, m, "%!(#5Li", ld);
    var r24: isize = strfmon(s, m, "%-14#5.4Li", ld);
    var r25: isize = strfmon(s, m, "%14#5.4Li", ld);
    var r26: isize = strfmon(s, m, "%Ln", d);
    var r27: isize = strfmon(s, m, "%n", ld);
    var r28: isize = strfmon(s, m, "%+(i", d);
    var r29: isize = strfmon(s, m, "%(+i", d);
    var r30: isize = strfmon(s, m, "%#.5n", d);
    var r31: isize = strfmon(s, m, "%#5.n", d);
    var r32: isize = strfmon(s, m, "%0#0.0n", d);
    var r33: isize = strfmon(s, m, "%^%");
    var r34: isize = strfmon(s, m, "%!%\n");
    var r35: isize = strfmon(s, m, "%5%\n");
    var r36: isize = strfmon(s, m, "%.5%\n");
    var r37: isize = strfmon(s, m, "%#5%\n");
    var r38: isize = strfmon(s, m, "%n%n", d);
    var r39: isize = strfmon(s, m, "");
    var r43: isize = strfmon(s, m, nullfmt);
    var r40: isize = strfmon(s, m, "%");
    var r41: isize = strfmon(s, m, "%n\0", d);
    var r42: isize = strfmon(s, m, "%^^n", d);
    return;
}
fn main() -> i32 {
    return 0;
}
