// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/c23-complex-1.c
// tags: portable c99 c23
// c-note: dg-do compile -std=c23 -pedantic-errors; the test defines a
// c-note: file-scope _Complex float a and dg-errors a++/++a/a--/--a in
// c-note: f (C2Y complex increment/decrement disallowed). SafeC has no
// c-note: _Complex type, so a becomes a ptr f32 placeholder (the
// c-note: _Decimal spelling, ok_c11-dfp-scanf-1.sc); the four ++/--
// c-note: statements are dropped, leaving an empty f. main is added
// c-note: (the C file is compile-only with no main). (Slot mapped from
// c-note: c23-complex-1.c; there is no c99_complex-5.C upstream.)
var a: ptr f32 = null;
fn f() -> void {
    return;
}
fn main() -> i32 {
    return 0;
}
