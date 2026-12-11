// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/ms_c90-printf-3.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do compile -std=iso9899:1990 -pedantic -Wformat; the MS
// c-note: twin of ok_c90-printf-3.sc: checks that the C90
// c-note: printf-family functions get their default format
// c-note: attributes in strict C90 mode while C99 and gettext
// c-note: functions do not (dg-warning/dg-bogus on each mismatched
// c-note: call). SafeC has no format checking and no preprocessor,
// c-note: so #include "format.h" is hand-resolved: stdio.h's FILE/
// c-note: stdout and the printf family are declared in extern "C"
// c-note: below (stdout is a C macro with no SafeC spelling, so it
// c-note: is a null-initialised ptr FILE global as in
// c-tests/ok_00189.sc), va_list is an opaque ptr void, and
// c-note: gettext/dgettext/dcgettext come from format.h; restrict
// c-note: is dropped. Every format literal goes through a str var
// c-note: and raw_ptr(s) as ptr const c_char. The mismatched %ld/%Y
// c-note: calls are kept verbatim: the checker does not validate
// c-note: format strings against variadic arguments, so they
// c-note: type-check as written. main is added (compile-only C).
extern "C" {
    type FILE;
    fn fprintf(f: ptr FILE, fmt: ptr const c_char, ...) -> c_int;
    fn printf(fmt: ptr const c_char, ...) -> c_int;
    fn fprintf_unlocked(f: ptr FILE, fmt: ptr const c_char, ...) -> c_int;
    fn printf_unlocked(fmt: ptr const c_char, ...) -> c_int;
    fn sprintf(s: ptr c_char, fmt: ptr const c_char, ...) -> c_int;
    fn vfprintf(f: ptr FILE, fmt: ptr const c_char, ap: ptr void) -> c_int;
    fn vprintf(fmt: ptr const c_char, ap: ptr void) -> c_int;
    fn vsprintf(s: ptr c_char, fmt: ptr const c_char, ap: ptr void) -> c_int;
    fn snprintf(s: ptr c_char, n: usize, fmt: ptr const c_char, ...) -> c_int;
    fn vsnprintf(s: ptr c_char, n: usize, fmt: ptr const c_char, ap: ptr void) -> c_int;
    fn gettext(msgid: ptr const c_char) -> ptr c_char;
    fn dgettext(domain: ptr const c_char, msgid: ptr const c_char) -> ptr c_char;
    fn dcgettext(domain: ptr const c_char, msgid: ptr const c_char, category: c_int) -> ptr c_char;
}
var stdout: ptr FILE = null;
fn foo(i: i32, s: ptr c_char, n: usize, v0: ptr void, v1: ptr void, v2: ptr void, v3: ptr void, v4: ptr void, v5: ptr void, v6: ptr void, v7: ptr void, v8: ptr void) -> void {
    var fd: str = "%d";
    var fld: str = "%ld";
    var fy: str = "%Y";
    var fstar: str = "%*.*d";
    var empty: str = "";
    var r1: c_int = fprintf(stdout, raw_ptr(fd) as ptr const c_char, i);
    var r2: c_int = fprintf(stdout, raw_ptr(fld) as ptr const c_char, i);
    var r3: c_int = printf(raw_ptr(fd) as ptr const c_char, i);
    var r4: c_int = printf(raw_ptr(fld) as ptr const c_char, i);
    var r5: c_int = fprintf_unlocked(stdout, raw_ptr(fld) as ptr const c_char, i);
    var r6: c_int = printf_unlocked(raw_ptr(fld) as ptr const c_char, i);
    var r7: c_int = sprintf(s, raw_ptr(fd) as ptr const c_char, i);
    var r8: c_int = sprintf(s, raw_ptr(fld) as ptr const c_char, i);
    var r9: c_int = vfprintf(stdout, raw_ptr(fd) as ptr const c_char, v0);
    var r10: c_int = vfprintf(stdout, raw_ptr(fy) as ptr const c_char, v1);
    var r11: c_int = vprintf(raw_ptr(fd) as ptr const c_char, v2);
    var r12: c_int = vprintf(raw_ptr(fy) as ptr const c_char, v3);
    var r13: c_int = vprintf(raw_ptr(fstar) as ptr const c_char, v8);
    var r14: c_int = vsprintf(s, raw_ptr(fd) as ptr const c_char, v4);
    var r15: c_int = vsprintf(s, raw_ptr(fy) as ptr const c_char, v5);
    var r16: c_int = snprintf(s, n, raw_ptr(fd) as ptr const c_char, i);
    var r17: c_int = snprintf(s, n, raw_ptr(fld) as ptr const c_char, i);
    var r18: c_int = vsnprintf(s, n, raw_ptr(fd) as ptr const c_char, v6);
    var r19: c_int = vsnprintf(s, n, raw_ptr(fy) as ptr const c_char, v7);
    var r20: c_int = printf(gettext(raw_ptr(fd) as ptr const c_char), i);
    var r21: c_int = printf(gettext(raw_ptr(fld) as ptr const c_char), i);
    var r22: c_int = printf(dgettext(raw_ptr(empty) as ptr const c_char, raw_ptr(fd) as ptr const c_char), i);
    var r23: c_int = printf(dgettext(raw_ptr(empty) as ptr const c_char, raw_ptr(fld) as ptr const c_char), i);
    var r24: c_int = printf(dcgettext(raw_ptr(empty) as ptr const c_char, raw_ptr(fd) as ptr const c_char, 0), i);
    var r25: c_int = printf(dcgettext(raw_ptr(empty) as ptr const c_char, raw_ptr(fld) as ptr const c_char, 0), i);
    return;
}
fn main() -> i32 {
    return 0;
}
