// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/c99-complex-3.c
// tags: portable c99
// c-note: dg-do compile -std=iso9899:1999 -pedantic-errors; the whole
// c-note: test is the declaration "float _Imaginary;", checked only
// c-note: for the syntax error (expected identifier) when _Imaginary
// c-note: is used instead of a name. SafeC has no _Imaginary type, so
// c-note: the declaration becomes a ptr f32 placeholder named a (the
// c-note: _Decimal spelling, ok_c11-dfp-scanf-1.sc); the dg-error
// c-note: itself has no SafeC equivalent. main is added (the C file
// c-note: is compile-only with no main).
var a: ptr f32 = null;
fn main() -> i32 {
    return 0;
}
