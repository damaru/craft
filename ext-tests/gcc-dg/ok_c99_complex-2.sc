// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/c99-complex-2.c
// tags: portable c99
// c-note: dg-do compile -std=iso9899:1999 -pedantic-errors; the test
// c-note: dg-errors the ++/-- operators on a _Complex double parameter
// c-note: (post/pre inc/dec, 6.5.2.4p1/6.5.3.1p1). SafeC has no
// c-note: _Complex type, so _Complex double becomes a ptr f64
// c-note: placeholder (the _Decimal spelling, ok_c11-dfp-scanf-1.sc);
// c-note: the four ++/-- statements are constraint violations with no
// c-note: SafeC equivalent and are dropped, leaving foo returning z.
// c-note: main is added (the C file is compile-only with no main).
fn foo(z: ptr f64) -> ptr f64 {
    return z;
}
fn main() -> i32 {
    return 0;
}
