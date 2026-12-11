// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/ms_miss-4.c
// tags: portable needs-cpp needs-libc c99
// c-note: dg-do compile target mingw -std=gnu99 -Wmissing-format-attribute;
// c-note: tests warnings on assigning function pointers with/without a
// c-note: format attribute (na2 = a and vna2 = va warn). Same
// c-note: hand-resolution as ok_ms_miss-3.sc: #define
// c-note: USE_SYSTEM_FORMATS and #include "format.h" resolved (nothing
// c-note: used), the format attributes dropped, so attr_t is the
// c-note: noattr_t function type (ptr const c_char) -> void (variadic
// c-note: ... dropped, E114) and vattr_t is the vnoattr_t type
// c-note: (ptr const c_char, ptr void) -> void with va_list as ptr
// c-note: void. The uninitialised C locals become vars initialised
// c-note: from the like-typed parameter (a null initializer for a
// c-note: fn-typed place fails E311), and the eight assignments below
// c-note: then overwrite them form-for-form, including va1 = va written
// c-note: twice in C. main added (no main in C).
type noattr_t = (ptr const c_char) -> void;
type attr_t = (ptr const c_char) -> void;
type vnoattr_t = (ptr const c_char, ptr void) -> void;
type vattr_t = (ptr const c_char, ptr void) -> void;
fn foo1(na: noattr_t, a: attr_t, vna: vnoattr_t, va: vattr_t) -> void {
    var na1: noattr_t = na;
    var na2: noattr_t = na;
    var a1: attr_t = a;
    var a2: attr_t = a;
    var vna1: vnoattr_t = vna;
    var vna2: vnoattr_t = vna;
    var va1: vattr_t = va;
    var va2: vattr_t = va;
    na1 = na;
    na2 = a;
    a1 = na;
    a2 = a;
    vna1 = vna;
    vna2 = va;
    va1 = vna;
    va1 = va;
    return;
}
fn main() -> i32 {
    return 0;
}
