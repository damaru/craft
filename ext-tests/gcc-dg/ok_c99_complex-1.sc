// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/c99-complex-1.c
// tags: portable c99
// c-note: dg-do compile -std=iso9899:1999 -pedantic-errors; the test
// c-note: checks that _Complex is allowed on float/double/long double,
// c-note: and dg-errors plain _Complex, _Complex int/long, and ~ for
// c-note: conjugation. SafeC has no _Complex type, so each complex
// c-note: object becomes a ptr f32/ptr f64 placeholder (the _Decimal
// c-note: spelling, ok_c11-dfp-scanf-1.sc): float _Complex/_Complex float
// c-note: -> ptr f32, double/long double/plain _Complex -> ptr f64; the
// c-note: GNU _Complex int/long forms become ptr i32/ptr c_long. foo
// c-note: returns its argument (the ~z conjugation dg-error is dropped;
// c-note: the placeholder is returned unchanged). main is added (the
// c-note: C file is compile-only with no main).
var a: ptr f32 = null;
var b: ptr f32 = null;
var c: ptr f64 = null;
var d: ptr f64 = null;
var e: ptr f64 = null;
var f: ptr f64 = null;
var g: ptr f64 = null;
var h: ptr i32 = null;
var i: ptr c_long = null;
fn foo(z: ptr f64) -> ptr f64 {
    return z;
}
fn main() -> i32 {
    return 0;
}
