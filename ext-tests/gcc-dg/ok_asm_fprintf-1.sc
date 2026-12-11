// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/asm_fprintf-1.c
// tags: portable needs-cpp needs-libc c99
// c-note: dg-do compile with -Wformat; the test checks format
// c-note: checking for GCC's internal asm_fprintf format: C90
// c-note: specifiers/flags/modifiers and the asm_fprintf extensions
// c-note: (%O %R %I %L %U %@, %r, %w...) are accepted, while floats,
// c-note: %p, %n, %hd, wrong argument types, wrong argument counts,
// c-note: empty/embedded-NUL/NULL/trailing-%/repeated-flag formats,
// c-note: a wide literal and %s with NULL warn, plus one plain
// c-note: printf mismatch. SafeC has no preprocessor, no GCC
// c-note: attributes and no format checker, so #include "format.h"
// c-note: is resolved by hand (only printf is used from it), the
// c-note: magic typedef long long __gcc_host_wide_int__; becomes
// c-note: type __gcc_host_wide_int__ = c_longlong (the spelling
// c-note: asm_fprintf %lld in this very file needs, matching
// c-note: format.h's llong), wint_t becomes c_uint and wchar_t *
// c-note: becomes ptr c_uint (the 32-bit wide spellings of
// c-note: c-tests/ok_00220.sc), long double has no SafeC spelling
// c-note: and becomes f64 (ok_00204.sc), llong/ullong become
// c-note: type aliases for c_longlong/c_ulonglong, and every call
// c-note: is kept verbatim in force through hand-written extern
// c-note: "C" variadic declarations; format literals go through
// c-note: str vars and raw_ptr(s) as ptr const c_char as in
// c-note: ok_c90-printf-3.sc, embedded NULs travel inside the str
// c-note: value, NULL becomes a null-initialized ptr const c_char
// c-note: var (a bare null argument aborts the checker, E399), the
// c-note: wide L"foo" cast becomes a c_uint array passed via
// c-note: raw_ptr as ptr const c_char, and (char *)0 for %s becomes
// c-note: that same null var under its ptr c_char spelling. SafeC
// c-note: does not validate format strings against variadic
// c-note: arguments, so acceptable and warned calls alike
// c-note: type-check as written. foo becomes a SafeC fn (no main
// c-note: in C, none added) returning void for C void.
extern "C" {
    fn asm_fprintf(fmt: ptr const c_char, ...) -> c_int;
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
type __gcc_host_wide_int__ = c_longlong;
type llong = c_longlong;
type ullong = c_ulonglong;
var wide: [4]c_uint = [102, 111, 111, ..];
var nullfmt: ptr const c_char = null;
var nulls: ptr c_char = null;
fn foo(i: i32, i1: i32, i2: i32, u: c_uint, d: f64, s: ptr c_char, p: ptr void, n: ptr i32, hn: ptr c_short, l: c_long, ul: c_ulong, ln: ptr c_long, ld: f64, lc: c_uint, ls: ptr c_uint, ll: llong, ull: ullong, un: ptr c_uint, cn: ptr const i32, ss: ptr c_schar, us: ptr c_uchar, css: ptr const c_schar, u1: c_uint, u2: c_uint) -> void {
    var r1: c_int = asm_fprintf("%%");
    var r2: c_int = asm_fprintf("%d%i%o%u%x%X%c%s%%", i, i, u, u, u, u, i, s);
    var r3: c_int = asm_fprintf("%ld%li%lo%lu%lx%lX", l, l, ul, ul, ul, ul);
    var r4: c_int = asm_fprintf("%lld%lli%llo%llu%llx%llX", ll, ll, ull, ull, ull, ull);
    var r5: c_int = asm_fprintf("%-d%-i%-o%-u%-x%-X%-c%-s", i, i, u, u, u, u, i, s);
    var r6: c_int = asm_fprintf("% d% i\n", i, i);
    var r7: c_int = asm_fprintf("%#o%#x%#X", u, u, u);
    var r8: c_int = asm_fprintf("%08d%08i%08o%08u%08x%08X", i, i, u, u, u, u);
    var r9: c_int = asm_fprintf("%d\n", i);
    var r10: c_int = asm_fprintf("%+d\n", i);
    var r11: c_int = asm_fprintf("%3d\n", i);
    var r12: c_int = asm_fprintf("%-3d\n", i);
    var r13: c_int = asm_fprintf("%.7d\n", i);
    var r14: c_int = asm_fprintf("%+9.4d\n", i);
    var r15: c_int = asm_fprintf("%.3ld\n", l);
    var r16: c_int = asm_fprintf("%d %lu\n", i, ul);
    var r17: c_int = asm_fprintf("%O%R%I%L%U%@");
    var r18: c_int = asm_fprintf("%r", i);
    var r19: c_int = asm_fprintf("%wd%wi%wo%wu%wx%wX", ll, ll, ull, ull, ull, ull);
    var r20: c_int = asm_fprintf("%f\n", d);
    var r21: c_int = asm_fprintf("%e\n", d);
    var r22: c_int = asm_fprintf("%E\n", d);
    var r23: c_int = asm_fprintf("%g\n", d);
    var r24: c_int = asm_fprintf("%G\n", d);
    var r25: c_int = asm_fprintf("%p\n", p);
    var r26: c_int = asm_fprintf("%n\n", n);
    var r27: c_int = asm_fprintf("%hd\n", i);
    var r28: c_int = asm_fprintf("%d", l);
    var r29: c_int = asm_fprintf("%wd", l);
    var r30: c_int = asm_fprintf("%d", ll);
    var r31: c_int = asm_fprintf("%*d\n", i1, i);
    var r32: c_int = asm_fprintf("%.*d\n", i2, i);
    var r33: c_int = asm_fprintf("%*.*ld\n", i1, i2, l);
    var r34: c_int = asm_fprintf("%ld", i);
    var r35: c_int = asm_fprintf("%s", n);
    var r36: c_int = asm_fprintf("%d%d", i);
    var r37: c_int = asm_fprintf("%d", i, i);
    var r38: c_int = asm_fprintf("");
    var f39: str = "\0";
    var r39: c_int = asm_fprintf(raw_ptr(f39) as ptr const c_char);
    var f40: str = "%d\0";
    var r40: c_int = asm_fprintf(raw_ptr(f40) as ptr const c_char, i);
    var f41: str = "%d\0%d";
    var r41: c_int = asm_fprintf(raw_ptr(f41) as ptr const c_char, i, i);
    var r42: c_int = asm_fprintf(nullfmt);
    var r43: c_int = asm_fprintf("%");
    var r44: c_int = asm_fprintf("%++d", i);
    var r45: c_int = asm_fprintf(raw_ptr(wide) as ptr const c_char);
    var r46: c_int = asm_fprintf("%s", nulls);
    var r47: c_int = printf("%d\n", ll);
    return;
}
