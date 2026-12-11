// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/digraph2.c
// tags: portable needs-cpp
// c-note: dg-do compile -std=c89; checks digraphs are NOT on in c89, for
// c-note: both preprocessor and compiler: the stray %> after main's body is
// c-note: a parse error (dg-error), and %:define glue is not a directive at
// c-note: all (dg-error "expected declaration"), so #ifdef glue is false and
// c-note: its #error does not fire. Hand-expanded (SafeC has no digraphs and
// c-note: no preprocessor): only main's ordinary body remains; the erroneous
// c-note: %> and the bogus %:define line are dropped.
fn main(argc: i32, argv: ptr ptr c_char) -> i32 {
    return 0;
}
