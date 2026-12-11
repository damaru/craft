// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/mi8.c
// tags: portable needs-cpp
// c-note: dg-do preprocess with -H; tests the multiple-include-guard
// c-note: suggestions in the -H output. SafeC has no preprocessor and
// c-note: no -H output, so the includes are hand-expanded: mi8a.h
// c-note: includes mi8c.h (an empty #ifndef GUARDC block), and mi8b.h
// c-note: is an #ifndef GUARDB block including mi8d.h (a lone comment),
// c-note: so both inclusions expand to nothing translatable. main is
// c-note: added (preprocess-only C file, no main).
fn main() -> i32 {
    return 0;
}
