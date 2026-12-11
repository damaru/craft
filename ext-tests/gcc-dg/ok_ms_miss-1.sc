// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/ms_miss-1.c
// tags: portable needs-cpp needs-libc c99
// c-note: dg-do compile target mingw -std=gnu99 -Wmissing-format-attribute;
// c-note: tests warnings for variadic functions that call vprintf/vscanf
// c-note: without a format attribute (foo, bar, vfoo warn; foo2 with
// c-note: __ms_printf__ attribute does not). #define USE_SYSTEM_FORMATS
// c-note: and #include "format.h" hand-resolved (only vprintf/vscanf
// c-note: used), va_list becomes ptr void (corpus spelling,
// c-note: ok_c90-printf-3.sc), va_start/va_end have no SafeC spelling
// c-note: and are dropped, leaving a null-initialised ptr void ap.
// c-note: A SafeC definition cannot be variadic (E114), so foo/bar keep
// c-note: only their fmt parameter, and foo2 becomes a bare foreign
// c-note: variadic declaration with its body dropped (ok_attr-5.sc).
// c-note: main added (compile-only C file, no main).
extern "C" {
    fn vprintf(fmt: ptr const c_char, ap: ptr void) -> c_int;
    fn vscanf(fmt: ptr const c_char, ap: ptr void) -> c_int;
    fn foo2(fmt: ptr const c_char, ...) -> void;
}
fn foo(fmt: ptr const c_char) -> void {
    var ap: ptr void = null;
    var r1: c_int = vprintf(fmt, ap);
    return;
}
fn bar(fmt: ptr const c_char) -> void {
    var ap: ptr void = null;
    var r1: c_int = vscanf(fmt, ap);
    return;
}
fn vfoo(fmt: ptr const c_char, arg: ptr void) -> void {
    var r1: c_int = vprintf(fmt, arg);
    return;
}
fn main() -> i32 {
    return 0;
}
