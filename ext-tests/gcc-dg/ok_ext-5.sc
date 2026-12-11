// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/ext-5.c
// tags: portable needs-cpp needs-libc c99
// c-note: dg-do compile -std=gnu99 -Wformat; the test checks the
// c-note: gettext/dgettext/dcgettext default format attributes: the
// c-note: %ld-with-int calls carry dg-warnings. SafeC has no format
// c-note: checking, so the mismatched calls type-check as written.
// c-note: #include "format.h" resolved by hand: only printf and the
// c-note: three gettext functions are used, declared in extern "C"
// c-note: with the c99.sc parameter spellings (as in ok_c90-printf-3.sc);
// c-note: every format literal goes through a str var and
// c-note: raw_ptr(s) as ptr const c_char. main added (compile-only).
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
    fn gettext(msgid: ptr const c_char) -> ptr c_char;
    fn dgettext(domain: ptr const c_char, msgid: ptr const c_char) -> ptr c_char;
    fn dcgettext(domain: ptr const c_char, msgid: ptr const c_char, category: c_int) -> ptr c_char;
}
fn foo(i: i32, l: c_long) -> void {
    var fd: str = "%d";
    var fld: str = "%ld";
    var empty: str = "";
    var r0: c_int = printf(gettext(raw_ptr(fd) as ptr const c_char), i);
    var r1: c_int = printf(gettext(raw_ptr(fld) as ptr const c_char), i);
    var r2: c_int = printf(dgettext(raw_ptr(empty) as ptr const c_char, raw_ptr(fd) as ptr const c_char), i);
    var r3: c_int = printf(dgettext(raw_ptr(empty) as ptr const c_char, raw_ptr(fld) as ptr const c_char), i);
    var r4: c_int = printf(dcgettext(raw_ptr(empty) as ptr const c_char, raw_ptr(fd) as ptr const c_char, 0), i);
    var r5: c_int = printf(dcgettext(raw_ptr(empty) as ptr const c_char, raw_ptr(fld) as ptr const c_char, 0), i);
    return;
}
fn main() -> i32 {
    return 0;
}
