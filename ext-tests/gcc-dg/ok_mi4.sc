// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/mi4.c
// tags: portable needs-cpp
// c-note: dg-do preprocess; undefining a header guard macro and
// c-note: re-including the same file once confused cpp's file cache.
// c-note: SafeC has no preprocessor, so the includes are hand-expanded:
// c-note: the first mi1c.h inclusion passes its #ifndef CPP_MIC_H guard
// c-note: and expands to int a;, then CPP_MIC_H is undefined, so the
// c-note: second inclusion passes the guard again and expands to int a;
// c-note: a second time. int a; becomes a zero-initialized item-level
// c-note: var. main is added (preprocess-only C file, no main).
var a: i32 = 0;
fn main() -> i32 {
    return 0;
}
