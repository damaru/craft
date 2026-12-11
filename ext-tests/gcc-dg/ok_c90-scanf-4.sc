// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/c90-scanf-4.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do compile -std=iso9899:1990 -pedantic -Wformat; the test
// c-note: checks that the C90 scanf-family functions get their default
// c-note: format attributes in strict C90 mode while the C99 v* forms and
// c-note: the gettext forms do not. SafeC has no format checking and no
// c-note: preprocessor, so #include "format.h" is resolved by hand: FILE *
// c-note: becomes ptr void and stdin becomes a null-initialised ptr void
// c-note: var (an extern variable cannot live in an extern "C" block),
// c-note: va_list becomes ptr void, and gettext/dgettext/dcgettext are
// c-note: declared by hand in extern "C". Empty-string format arguments
// c-note: to dgettext/dcgettext stay as inline literals, which the
// c-note: checker accepts for ptr const c_char parameters (compare
// c-note: ok_c90-printf-1.sc). The checker does not validate format
// c-note: strings against variadic arguments, so the warned-about forms
// c-note: (%ld into int *, %Y into va_list) type-check as written. main
// c-note: is added (the C file is compile-only with no main).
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
    var r7: c_int = vfscanf(stdin, "%Y", v1);
    var r8: c_int = vscanf("%d", v2);
    var r9: c_int = vscanf("%Y", v3);
    var r10: c_int = vsscanf(s, "%d", v4);
    var r11: c_int = vsscanf(s, "%Y", v5);
    var r12: c_int = scanf(gettext("%d"), ip);
    var r13: c_int = scanf(gettext("%ld"), ip);
    var r14: c_int = scanf(dgettext("", "%d"), ip);
    var r15: c_int = scanf(dgettext("", "%ld"), ip);
    var r16: c_int = scanf(dcgettext("", "%d", 0), ip);
    var r17: c_int = scanf(dcgettext("", "%ld", 0), ip);
    return;
}
fn main() -> i32 {
    return 0;
}
