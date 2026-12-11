// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/miss-1.c
// tags: portable needs-cpp needs-libc c99
// c-note: dg-do compile -Wmissing-format-attribute; tests warnings
// c-note: for variadic functions that call vprintf/vscanf without a
// c-note: format attribute (foo, bar, vfoo warn; foo2 with the
// c-note: attribute does not). #include "format.h" is hand-resolved
// c-note: (only vprintf/vscanf used), va_list becomes ptr void (the
// c-note: corpus spelling, ok_c90-printf-3.sc), va_start/va_end have no
// c-note: SafeC spelling and are dropped, leaving a null-initialised
// c-note: ptr void ap local. A SafeC definition cannot be variadic
// c-note: (E114, a variadic function must be foreign), so foo/bar keep
// c-note: only their fmt parameter, and foo2 (whose __attribute__
// c-note: format is dropped, SafeC having no format checking) becomes
// c-note: a bare foreign variadic declaration with its body dropped as
// c-note: in ok_attr-5.sc. main is added (compile-only C file, no main).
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
