// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/attr-5.c
// tags: portable c99 needs-libc
// c-note: dg-do compile -std=gnu99 -Wformat; tests that the default
// scanf/sscanf format attributes are silently ignored when the
// functions are redeclared incompatibly: a static scanf (format.h is
// deliberately not included) and an sscanf without variable arguments.
// There is no format.h to resolve. C's static has no SafeC spelling,
// so scanf is a plain extern "C" variadic fn here; a SafeC function
// definition must not be variadic (E114, a variadic function must be
// foreign), so the dummy static definition's `return 0` body becomes
// the foreign declaration alone and the body is dropped. sscanf keeps
// its declared non-variadic shape (ptr const c_char, ptr const
// c_char, ptr i32) -> c_int, with restrict dropped. foo's calls are
// kept form-for-form; the dg-warning "conflict" on the sscanf
// redeclaration and the dg-bogus "format" lines have no SafeC
// counterpart. C's const char*/int* params become ptr const c_char
// passthrough and ptr i32 passthrough.
extern "C" {
    fn scanf(fmt: ptr const c_char, ...) -> c_int;
    fn sscanf(s: ptr const c_char, fmt: ptr const c_char, out: ptr i32) -> c_int;
}
fn foo(s: ptr const c_char, p: ptr i32) -> void {
    var r1: c_int = scanf("%ld", p);
    var r2: c_int = sscanf(s, "%ld", p);
}
