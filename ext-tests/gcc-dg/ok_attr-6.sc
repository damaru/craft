// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/attr-6.c
// tags: portable c99 needs-libc
// c-note: dg-do compile -std=gnu89 -Wformat; tests that the default
// format attributes are applied to implicitly declared functions:
// foo calls scanf("%ld", p) with no declaration in scope (format.h
// is deliberately not included; printf is excluded in C as a builtin).
// SafeC has no implicit declarations, so the call needs a declaration:
// scanf is spelled by hand as the plain extern "C" variadic fn
// (ptr const c_char, ...) -> c_int the C99 prelude table carries for
// stdio.h. foo's call is kept form-for-form; the dg-warning "12:
// format" on the call and the dg-warning "implicit" on the implicit
// declaration have no SafeC counterpart. C's const char*/int*
// params become ptr const c_char passthrough and ptr i32 passthrough.
extern "C" {
    fn scanf(fmt: ptr const c_char, ...) -> c_int;
}
fn foo(s: ptr const c_char, p: ptr i32) -> void {
    var r1: c_int = scanf("%ld", p);
}
