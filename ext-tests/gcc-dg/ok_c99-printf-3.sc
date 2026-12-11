// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/c99-printf-3.c
// tags: portable needs-cpp needs-libc c99
// c-note: dg-do compile -std=iso9899:1999 -pedantic -Wformat; the test
// c-note: checks that the C99 v*-family and plain printf-family
// c-note: functions get their default format attributes in strict C99
// c-note: mode while the unlocked and gettext forms do not. SafeC has
// c-note: no format checking and no preprocessor, so #include
// c-note: "format.h" is resolved by hand: FILE * becomes ptr void and
// c-note: stdout becomes a null-initialised ptr void var (an extern
// c-note: variable cannot live in an extern "C" block), va_list becomes
// c-note: ptr void, and gettext/dgettext/dcgettext are declared by
// c-note: hand in extern "C". Empty-string format arguments to
// c-note: dgettext/dcgettext stay as inline literals, which the
// c-note: checker accepts for ptr const c_char parameters (compare
// c-note: ok_c90-printf-1.sc). The checker does not validate format
// c-note: strings against variadic arguments, so the warned-about
// c-note: forms (%ld into int, %Y into va_list) type-check as written.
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
fn foo(i: i32, s: ptr c_char, n: usize, v0: ptr void, v1: ptr void, v2: ptr void, v3: ptr void, v4: ptr void, v5: ptr void, v6: ptr void, v7: ptr void) -> void {
    var r0: c_int = fprintf(stdout, "%d", i);
    var r1: c_int = fprintf(stdout, "%ld", i);
    var r2: c_int = printf("%d", i);
    var r3: c_int = printf("%ld", i);
    var r4: c_int = fprintf_unlocked(stdout, "%ld", i);
    var r5: c_int = printf_unlocked("%ld", i);
    var r6: c_int = sprintf(s, "%d", i);
    var r7: c_int = sprintf(s, "%ld", i);
    var r8: c_int = snprintf(s, n, "%d", i);
    var r9: c_int = snprintf(s, n, "%ld", i);
    var r10: c_int = vfprintf(stdout, "%d", v0);
    var r11: c_int = vfprintf(stdout, "%Y", v1);
    var r12: c_int = vprintf("%d", v0);
    var r13: c_int = vprintf("%Y", v1);
    var r14: c_int = vsprintf(s, "%d", v0);
    var r15: c_int = vsprintf(s, "%Y", v1);
    var r16: c_int = vsnprintf(s, n, "%d", v0);
    var r17: c_int = vsnprintf(s, n, "%Y", v1);
    var r18: c_int = printf(gettext("%d"), i);
    var r19: c_int = printf(gettext("%ld"), i);
    var r20: c_int = printf(dgettext("", "%d"), i);
    var r21: c_int = printf(dgettext("", "%ld"), i);
    var r22: c_int = printf(dcgettext("", "%d", 0), i);
    var r23: c_int = printf(dcgettext("", "%ld", 0), i);
    return;
}
fn main() -> i32 {
    return 0;
}
