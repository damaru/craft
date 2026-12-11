// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/diag-1.c
// tags: portable needs-cpp needs-libc c99
// c-note: dg-do compile -std=gnu99 -Wformat; checks diagnostic wording
// c-note: (%hhf refers to hh, %llf to ll, %zu to size_t). SafeC has no
// c-note: format checking, so the warned-about forms type-check as
// c-note: written. #include "format.h" resolved by hand (only printf
// c-note: used). main added (compile-only C file, no main).
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn foo(d: f64) -> void {
    var r0: c_int = printf("%hhf", d);
    var r1: c_int = printf("%llf", d);
    var r2: c_int = printf("%zu", d);
    return;
}
fn main() -> i32 {
    return 0;
}
