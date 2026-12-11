// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/ms-format2.c
// tags: portable needs-cpp needs-libc c99
// c-note: dg-do compile -std=iso9899:1999 -pedantic -Wformat
// c-note: -Wno-pedantic-ms-format (target mingw only); tests the MS
// c-note: %I32/%I64 length modifiers with mismatched float/double/
// c-note: void* arguments (dg-warning "bad argument types" on each).
// c-note: SafeC has no format checking, so the mismatched forms
// c-note: type-check as written. The #ifdef _WIN64 XXX macro is
// c-note: resolved by hand: on this 64-bit target _WIN64 is defined,
// c-note: so XXX is "%I64x". #include "format.h" is hand-resolved
// c-note: (only printf is used), printf declared variadic.
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn foo(f: f32, d: f64, p: ptr void) -> void {
    var r1: c_int = printf("%I64x", p);
    var r2: c_int = printf("%I32x", f);
    var r3: c_int = printf("%I64x", d);
    return;
}
fn main() -> i32 {
    return 0;
}
