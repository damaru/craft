// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/ms_miss-2.c
// tags: portable needs-cpp needs-libc c99
// c-note: dg-do compile target mingw -std=gnu99 -Wmissing-format-attribute;
// c-note: tests that no warning fires when foo has no format-like
// c-note: parameter (the vprintf call with a string-literal format is
// c-note: dg-bogus). #define USE_SYSTEM_FORMATS and #include
// c-note: "format.h" hand-resolved (only vprintf used), va_list becomes
// c-note: ptr void (corpus spelling, ok_c90-printf-3.sc),
// c-note: va_start/va_end have no SafeC spelling and are dropped,
// c-note: leaving a null-initialised ptr void ap local. A SafeC
// c-note: definition cannot be variadic (E114), so foo keeps only its
// c-note: int parameter. main added (compile-only C file, no main).
extern "C" {
    fn vprintf(fmt: ptr const c_char, ap: ptr void) -> c_int;
}
fn foo(i: i32) -> void {
    var ap: ptr void = null;
    var r1: c_int = vprintf("Foo %s bar %s", ap);
    return;
}
fn main() -> i32 {
    return 0;
}
