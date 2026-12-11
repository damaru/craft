// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/c23-complex-2.c
// tags: portable c99 c23
// c-note: dg-do compile -std=c23 -pedantic; the test defines a
// c-note: file-scope _Complex float a and dg-warns a++/++a/a--/--a in
// c-note: f (C2Y complex increment/decrement warned about in pedantic
// c-note: C23). SafeC has no _Complex type, so a becomes a ptr f32
// c-note: placeholder (the _Decimal spelling, ok_c11-dfp-scanf-1.sc);
// c-note: the four ++/-- statements are dropped, leaving an empty f.
// c-note: main is added (the C file is compile-only with no main).
// c-note: (Slot mapped from c23-complex-2.c; no c99_complex-6.C upstream.)
var a: ptr f32 = null;
fn f() -> void {
    return;
}
fn main() -> i32 {
    return 0;
}
