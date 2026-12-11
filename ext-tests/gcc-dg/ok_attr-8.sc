// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/attr-8.c
// tags: portable c99 needs-cpp needs-libc
// c-note: dg-do compile -std=gnu99 -Wformat; the test verifies that the
// c-note: gnu_printf format attribute (stated via FORMAT(gnu_attr_printf, 1, 2)
// c-note: in format.h, with DONT_GNU_PROTOTYPE defined) accepts qualified
// c-note: narrow char pointer parameters but rejects void *, char ** and
// c-note: wchar_t * (the three dg-error lines). SafeC has no __attribute__
// c-note: and no format checking, so the FORMAT macro and the format.h
// c-note: include are resolved by hand and dropped, and only the accepted
// c-note: declarations survive as hand-written extern "C" variadic decls:
// c-note: char *, const char *, char *restrict (restrict dropped, Q73) and
// c-note: volatile char * / const volatile char * (volatile has no SafeC
// c-note: qualifier spelling; written as plain ptr c_char) are all accepted
// c-note: spelling for the first parameter. The three rejected forms from
// c-note: the dg-error lines are kept as declarations too (SafeC has no
// c-note: format checking, so the checker accepts them): void * is
// c-note: ptr void, char ** is ptr ptr c_char, and wchar_t * is ptr c_uint
// c-note: (wchar_t is the 32-bit code point type on this platform).
extern "C" {
    fn fpc_1_2(a: ptr c_char, ...) -> void;
    fn fpcc_1_2(a: ptr const c_char, ...) -> void;
    fn frpc_1_2(a: ptr c_char, ...) -> void;
    fn fpvc_1_2(a: ptr c_char, ...) -> void;
    fn fpcvc_1_2(a: ptr const c_char, ...) -> void;
    fn fpv_1_2(a: ptr void, ...) -> void;
    fn fppc_1_2(a: ptr ptr c_char, ...) -> void;
    fn fpwc_1_2(a: ptr c_uint, ...) -> void;
}
