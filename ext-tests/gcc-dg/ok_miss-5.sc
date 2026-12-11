// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/miss-5.c
// tags: portable needs-cpp needs-libc c99
// c-note: dg-do compile -Wmissing-format-attribute; tests warnings
// c-note: on returning function pointers with/without a format
// c-note: attribute (foo1's return a and foo3's return va warn).
// c-note: Same hand-resolution as ok_miss-3.sc: #define
// c-note: DONT_GNU_PROTOTYPE and #include "format.h" resolved
// c-note: (nothing used), the format attributes dropped, so attr_t
// c-note: is the noattr_t function type (ptr const c_char) -> void
// c-note: (variadic ... dropped, E114) and vattr_t is the vnoattr_t
// c-note: type (ptr const c_char, ptr void) -> void with va_list as
// c-note: ptr void. The if/else returns are kept form-for-form.
// (In C the else branches are the warned lines; with the attributes
// c-note: dropped the attributed and unattributed types coincide.)
// main is added (compile-only C file, no main).
type noattr_t = (ptr const c_char) -> void;
type attr_t = (ptr const c_char) -> void;
type vnoattr_t = (ptr const c_char, ptr void) -> void;
type vattr_t = (ptr const c_char, ptr void) -> void;
fn foo1(na: noattr_t, a: attr_t, i: i32) -> noattr_t {
    if (i != 0) {
        return na;
    } else {
        return a;
    }
}
fn foo2(na: noattr_t, a: attr_t, i: i32) -> attr_t {
    if (i != 0) {
        return na;
    } else {
        return a;
    }
}
fn foo3(vna: vnoattr_t, va: vattr_t, i: i32) -> vnoattr_t {
    if (i != 0) {
        return vna;
    } else {
        return va;
    }
}
fn foo4(vna: vnoattr_t, va: vattr_t, i: i32) -> vattr_t {
    if (i != 0) {
        return vna;
    } else {
        return va;
    }
}
fn main() -> i32 {
    return 0;
}
