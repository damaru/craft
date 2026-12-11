// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/c23-complex-3.c
// tags: portable c99 c23
// c-note: dg-do compile -std=c23 -pedantic-errors -Wno-c23-c2y-compat;
// c-note: the test defines a file-scope _Complex float a and calls
// c-note: a++/++a/a--/--a in f with no diagnostic (allowed by the
// c-note: -Wno- flag). SafeC has no _Complex type, so a becomes a
// c-note: ptr f32 placeholder (the _Decimal spelling,
// c-note: ok_c11-dfp-scanf-1.sc); the four ++/-- statements have no
// c-note: SafeC equivalent on the placeholder and are dropped, leaving
// c-note: an empty f. main is added (the C file is compile-only with
// c-note: no main). (Slot mapped from c23-complex-3.c; no
// c99_complex-7.C upstream.)
var a: ptr f32 = null;
fn f() -> void {
    return;
}
fn main() -> i32 {
    return 0;
}
