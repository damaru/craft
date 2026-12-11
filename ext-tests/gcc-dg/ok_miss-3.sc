// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/miss-3.c
// tags: portable needs-cpp needs-libc c99
// c-note: dg-do compile -Wmissing-format-attribute; tests warnings
// c-note: on initialising function pointers with/without a format
// c-note: attribute (na2 and vna2 warn). #define DONT_GNU_PROTOTYPE
// c-note: and #include "format.h" are hand-resolved (nothing in
// c-note: format.h is used). The __attribute__((format(...))) on the
// c-note: attr_t/vattr_t typedefs is dropped (SafeC has no attributes
// c-note: or format checking), so each attributed type collapses to
// c-note: the same function type as its unattributed counterpart:
// c-note: noattr_t and attr_t are both (ptr const c_char) -> void with
// c-note: the variadic ... dropped (SafeC fn types cannot spell ...
// c-note: E114; a variadic function must be foreign), and vnoattr_t
// c-note: and vattr_t are both (ptr const c_char, ptr void) -> void
// c-note: with va_list as ptr void. The four initialisations are kept
// c-note: form-for-form. main is added (compile-only C file, no main).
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
