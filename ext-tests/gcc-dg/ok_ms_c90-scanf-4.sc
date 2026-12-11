// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/ms_c90-scanf-4.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do compile -std=iso9899:1990 -pedantic -Wformat; the MS
// c-note: twin of ok_c90-scanf-4.sc: checks that the C90
// c-note: scanf-family functions get their default format
// c-note: attributes in strict C90 mode while the C99 v* forms and
// c-note: the gettext forms do not. Unlike the non-MS twin this
// c-note: file has no %Y calls: the v* forms appear only with "%d".
// c-note: SafeC has no format checking and no preprocessor, so
// c-note: #include "format.h" is hand-resolved: FILE * becomes
// c-note: ptr void and stdin becomes a null-initialised ptr void
// c-note: var (an extern variable cannot live in an extern "C"
// c-note: block), va_list becomes ptr void, and
// c-note: gettext/dgettext/dcgettext are declared by hand in
// c-note: extern "C". Empty-string format arguments to
// c-note: dgettext/dcgettext stay as inline literals, which the
// c-note: checker accepts for ptr const c_char parameters. The
// c-note: checker does not validate format strings against
// c-note: variadic arguments, so the warned-about %ld forms
// c-note: type-check as written. main is added (compile-only C).
extern "C" {
    fn fscanf(f: ptr void, fmt: ptr const c_char, ...) -> c_int;
    fn scanf(fmt: ptr const c_char, ...) -> c_int;
    fn sscanf(s: ptr const c_char, fmt: ptr const c_char, ...) -> c_int;
    fn vfscanf(f: ptr void, fmt: ptr const c_char, ap: ptr void) -> c_int;
    fn vscanf(fmt: ptr const c_char, ap: ptr void) -> c_int;
    fn vsscanf(s: ptr const c_char, fmt: ptr const c_char, ap: ptr void) -> c_int;
    fn gettext(msgid: ptr const c_char) -> ptr const c_char;
    fn dgettext(domainname: ptr const c_char, msgid: ptr const c_char) -> ptr const c_char;
    fn dcgettext(domainname: ptr const c_char, msgid: ptr const c_char, category: c_int) -> ptr const c_char;
}
var stdin: ptr void = null;
fn foo(ip: ptr i32, s: ptr c_char, v0: ptr void, v1: ptr void, v2: ptr void, v3: ptr void, v4: ptr void, v5: ptr void) -> void {
    var r0: c_int = fscanf(stdin, "%d", ip);
    var r1: c_int = fscanf(stdin, "%ld", ip);
    var r2: c_int = scanf("%d", ip);
    var r3: c_int = scanf("%ld", ip);
    var r4: c_int = sscanf(s, "%d", ip);
    var r5: c_int = sscanf(s, "%ld", ip);
    var r6: c_int = vfscanf(stdin, "%d", v0);
    var r7: c_int = vscanf("%d", v2);
    var r8: c_int = vsscanf(s, "%d", v4);
    var r9: c_int = scanf(gettext("%d"), ip);
    var r10: c_int = scanf(gettext("%ld"), ip);
    var r11: c_int = scanf(dgettext("", "%d"), ip);
    var r12: c_int = scanf(dgettext("", "%ld"), ip);
    var r13: c_int = scanf(dcgettext("", "%d", 0), ip);
    var r14: c_int = scanf(dcgettext("", "%ld", 0), ip);
}
fn main() -> i32 {
    return 0;
}
