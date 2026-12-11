// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/ms_miss-6.c
// tags: portable needs-cpp needs-libc c99
// c-note: dg-do compile target mingw -std=gnu99 -Wmissing-format-attribute;
// c-note: tests warnings on passing function pointers with/without a
// c-note: format attribute to foo1/foo3 (the attributed arguments
// c-note: warn). Same hand-resolution as ok_ms_miss-3.sc: #define
// c-note: USE_SYSTEM_FORMATS and #include "format.h" resolved (nothing
// c-note: used), the format attributes dropped. SafeC fn types cannot
// c-note: spell a variadic ... (E114) and a call through a fn-typed
// c-note: parameter with a str literal fails E300, so the four
// c-note: parameters become the corpus opaque ptr void slots
// c-note: (ok_attr-7.sc) and foo1..foo4 become hand-written extern
// c-note: "C" declarations taking ptr void; the eight calls are kept
// c-note: form-for-form passing the slots. main added (no main in C).
extern "C" {
    fn foo1(na: ptr void) -> void;
    fn foo2(a: ptr void) -> void;
    fn foo3(vna: ptr void) -> void;
    fn foo4(va: ptr void) -> void;
}
fn foo(na: ptr void, a: ptr void, vna: ptr void, va: ptr void) -> void {
    foo1(na);
    foo1(a);
    foo2(na);
    foo2(a);
    foo3(vna);
    foo3(va);
    foo4(vna);
    foo4(va);
    return;
}
fn main() -> i32 {
    return 0;
}
