// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/diag-2.c
// tags: portable needs-cpp needs-libc c99
// c-note: dg-do compile -std=gnu99 -Wformat; checks proper type names
// c-note: in format diagnostics (char * for %s, size_t * for %zu).
// c-note: SafeC has no format checking, so the warned-about forms
// c-note: type-check as written; &d is spelled (&d) as ptr f64 (an
// c-note: explicit unsafe block is E399). #include "format.h" resolved
// c-note: by hand (printf/scanf used). main added (compile-only file).
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
    fn scanf(fmt: ptr const c_char, ...) -> c_int;
}
fn foo(d: f64) -> void {
    var r0: c_int = printf("%s", (&d) as ptr f64);
    var r1: c_int = scanf("%zu", (&d) as ptr f64);
    return;
}
fn main() -> i32 {
    return 0;
}
