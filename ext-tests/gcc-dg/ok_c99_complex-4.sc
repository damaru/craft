// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/c90-complex-1.c
// tags: portable c99
// c-note: dg-do compile -std=iso9899:1990 -pedantic-errors; the whole
// c-note: test is the declaration "_Complex double foo;", checked only
// c-note: for the dg-error "_Complex not in C90". SafeC has no
// c-note: _Complex type, so the declaration becomes a ptr f64
// c-note: placeholder (the _Decimal spelling, ok_c11-dfp-scanf-1.sc);
// c-note: the dg-error itself has no SafeC equivalent. main is added
// c-note: (the C file is compile-only with no main). (Slot mapped from
// c-note: c90-complex-1.c; there is no c99_complex-4.C upstream.)
var foo: ptr f64 = null;
fn main() -> i32 {
    return 0;
}
