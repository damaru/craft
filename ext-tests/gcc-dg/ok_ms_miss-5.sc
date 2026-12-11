// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/ms_miss-5.c
// tags: portable needs-cpp needs-libc c99
// c-note: dg-do compile target mingw -std=gnu99 -Wmissing-format-attribute;
// c-note: tests warnings on returning function pointers with/without a
// c-note: format attribute (foo1's return a and foo3's return va warn).
// c-note: Same hand-resolution as ok_ms_miss-3.sc: #define
// c-note: USE_SYSTEM_FORMATS and #include "format.h" resolved (nothing
// c-note: used), the format attributes dropped, so attr_t is the
// c-note: noattr_t function type (ptr const c_char) -> void (variadic
// c-note: ... dropped, E114) and vattr_t is the vnoattr_t type
// c-note: (ptr const c_char, ptr void) -> void with va_list as ptr
// c-note: void. The if/else returns are kept form-for-form; in C the
// c-note: else branches are the warned lines, but with attributes
// c-note: dropped the types coincide. main added (no main in C).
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
