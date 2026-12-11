// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/ms_c99-printf-3.c
// tags: portable needs-cpp needs-libc c99
// c-note: dg-do compile on *-*-mingw* -std=iso9899:1999 -pedantic
// c-note: -Wformat; C99 printf-family functions get default format
// c-note: attributes but gettext/unlocked forms do not; MSABI %lld and
// c-note: %Lg (8-byte long double) accepted since MSVCR80/UCRT.
// c-note: SafeC has no format checking and no preprocessor, so
// c-note: #include "format.h" (USE_SYSTEM_FORMATS) is resolved by hand:
// c-note: FILE * becomes ptr void and stdout a null-initialised ptr void
// c-note: var (extern variables cannot live in an extern "C" block),
// c-note: va_list becomes ptr void, long long is c_longlong, long is
// c-note: c_long ((long) i cast as `i as c_long`), long double has no
// c-note: SafeC spelling so it becomes f64, and gettext/dgettext/
// c-note: dcgettext are declared by hand (as in ok_c99-printf-3.sc).
// c-note: The checker does not validate format strings against variadic
// c-note: arguments, so warned-about forms type-check as written.
// c-note: main is added (compile-only C file, no main).
extern "C" {
    fn fprintf(f: ptr void, fmt: ptr const c_char, ...) -> c_int;
    fn printf(fmt: ptr const c_char, ...) -> c_int;
    fn fprintf_unlocked(f: ptr void, fmt: ptr const c_char, ...) -> c_int;
    fn printf_unlocked(fmt: ptr const c_char, ...) -> c_int;
    fn sprintf(s: ptr c_char, fmt: ptr const c_char, ...) -> c_int;
    fn snprintf(s: ptr c_char, n: usize, fmt: ptr const c_char, ...) -> c_int;
    fn vfprintf(f: ptr void, fmt: ptr const c_char, ap: ptr void) -> c_int;
    fn vprintf(fmt: ptr const c_char, ap: ptr void) -> c_int;
    fn vsprintf(s: ptr c_char, fmt: ptr const c_char, ap: ptr void) -> c_int;
    fn vsnprintf(s: ptr c_char, n: usize, fmt: ptr const c_char, ap: ptr void) -> c_int;
    fn gettext(msgid: ptr const c_char) -> ptr const c_char;
    fn dgettext(domainname: ptr const c_char, msgid: ptr const c_char) -> ptr const c_char;
    fn dcgettext(domainname: ptr const c_char, msgid: ptr const c_char, category: c_int) -> ptr const c_char;
}
var stdout: ptr void = null;
fn foo(i: i32, s: ptr c_char, n: usize, l: c_long, ll: c_longlong, d: f64, ld: f64, v0: ptr void, v1: ptr void, v2: ptr void, v3: ptr void, v4: ptr void, v5: ptr void, v6: ptr void, v7: ptr void) -> void {
    var r0: c_int = fprintf(stdout, "%d", i);
    var r1: c_int = fprintf(stdout, "%ld", i);
    var r2: c_int = printf("%d", i);
    var r3: c_int = printf("%ld", i);
    var r4: c_int = printf("%lld", i);
    var r5: c_int = printf("%lld", l);
    var r6: c_int = printf("%lld", ll);
    var r7: c_int = printf("%llu", i);
    var r8: c_int = printf("%llu", l);
    var r9: c_int = printf("%llu", ll);
    var r10: c_int = printf("%llx", i);
    var r11: c_int = printf("%llx", l);
    var r12: c_int = printf("%llx", ll);
    var r13: c_int = printf("%Lg", d);
    var r14: c_int = printf("%Lg", ld);
    var r15: c_int = printf("%Le", d);
    var r16: c_int = printf("%Le", ld);
    var r17: c_int = printf("%Lf", d);
    var r18: c_int = printf("%Lf", ld);
    var r19: c_int = fprintf_unlocked(stdout, "%ld", i);
    var r20: c_int = printf_unlocked("%ld", i);
    var r21: c_int = sprintf(s, "%d", i);
    var r22: c_int = sprintf(s, "%ld", i);
    var r23: c_int = snprintf(s, n, "%d", i);
    var r24: c_int = snprintf(s, n, "%ld", i);
    var r25: c_int = vfprintf(stdout, "%d", v0);
    var r26: c_int = vfprintf(stdout, "%Y", v1);
    var r27: c_int = vprintf("%d", v0);
    var r28: c_int = vprintf("%Y", v1);
    var r29: c_int = vsprintf(s, "%d", v0);
    var r30: c_int = vsprintf(s, "%Y", v1);
    var r31: c_int = vsnprintf(s, n, "%d", v0);
    var r32: c_int = vsnprintf(s, n, "%Y", v1);
    var r33: c_int = printf(gettext("%d"), i);
    var r34: c_int = printf(gettext("%ld"), i as c_long);
    var r35: c_int = printf(dgettext("", "%d"), i);
    var r36: c_int = printf(dgettext("", "%ld"), i as c_long);
    var r37: c_int = printf(dcgettext("", "%d", 0), i);
    var r38: c_int = printf(dcgettext("", "%ld", 0), i as c_long);
    return;
}
fn main() -> i32 {
    return 0;
}
