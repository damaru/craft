// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/miss-2.c
// tags: portable needs-cpp needs-libc c99
// c-note: dg-do compile -Wmissing-format-attribute; tests that no
// c-note: warning fires when foo has no format-like parameter (the
// c-note: vprintf call with a string-literal format is dg-bogus).
// c-note: #include "format.h" is hand-resolved (only vprintf used),
// c-note: va_list becomes ptr void (the corpus spelling,
// c-note: ok_c90-printf-3.sc), va_start/va_end have no SafeC spelling
// c-note: and are dropped, leaving a null-initialised ptr void ap
// c-note: local. A SafeC definition cannot be variadic (E114, a
// c-note: variadic function must be foreign), so foo keeps only its
// c-note: int parameter. main is added (compile-only C file, no main).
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
