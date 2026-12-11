// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/ms_miss-3.c
// tags: portable needs-cpp needs-libc c99
// c-note: dg-do compile target mingw -std=gnu99 -Wmissing-format-attribute;
// c-note: tests warnings on initialising function pointers with/without
// c-note: a format attribute (na2 and vna2 warn). #define
// c-note: USE_SYSTEM_FORMATS and #include "format.h" hand-resolved
// c-note: (nothing in format.h is used). The __attribute__ format on
// c-note: the attr_t/vattr_t typedefs is dropped (SafeC has no
// c-note: attributes or format checking), so each attributed type
// c-note: collapses to the same function type as its unattributed
// c-note: counterpart: noattr_t and attr_t are both
// c-note: (ptr const c_char) -> void with the variadic ... dropped
// c-note: (SafeC fn types cannot spell ... E114), and vnoattr_t and
// c-note: vattr_t are both (ptr const c_char, ptr void) -> void with
// c-note: va_list as ptr void. The eight initialisations are kept
// c-note: form-for-form. main added (compile-only C file, no main).
type noattr_t = (ptr const c_char) -> void;
type attr_t = (ptr const c_char) -> void;
type vnoattr_t = (ptr const c_char, ptr void) -> void;
type vattr_t = (ptr const c_char, ptr void) -> void;
fn foo1(na: noattr_t, a: attr_t, vna: vnoattr_t, va: vattr_t) -> void {
    var na1: noattr_t = na;
    var na2: noattr_t = a;
    var a1: attr_t = na;
    var a2: attr_t = a;
    var vna1: vnoattr_t = vna;
    var vna2: vnoattr_t = va;
    var va1: vattr_t = vna;
    var va2: vattr_t = va;
    return;
}
fn main() -> i32 {
    return 0;
}
