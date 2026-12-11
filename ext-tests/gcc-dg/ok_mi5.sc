// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/mi5.c
// tags: portable needs-cpp
// c-note: dg-do preprocess with -nostdinc -H -C; tests the
// c-note: ignore-redundant-include facility by checking the -H output
// c-note: lines naming mi1c.h. SafeC has no preprocessor and no -H
// c-note: output, so the includes are hand-expanded: mi1c.h passes its
// c-note: #ifndef CPP_MIC_H guard on the first inclusion, expanding to
// c-note: int a;, and the second inclusion is suppressed entirely by
// c-note: the guard, expanding to nothing. int a; becomes a
// c-note: zero-initialized item-level var. main is added
// c-note: (preprocess-only C file, no main).
var a: i32 = 0;
fn main() -> i32 {
    return 0;
}
