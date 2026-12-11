// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/extratokens2.c
// tags: portable needs-cpp
// c-note: dg-do preprocess with -Wno-endif-labels; the file is only
// c-note: #if/#else/#endif directives with extra tokens (foo, /, file.c
// c-note: line marker, and KERNEL labels under #ifdef KERNEL, which is
// c-note: undefined so that branch is dropped). Hand-expanded: #if 1
// c-note: takes the inner #if 0/#else branch - nothing, so no code
// c-note: remains. SafeC has no preprocessor, so only main remains
// c-note: (compile/preprocess-only C file, no main originally).
fn main() -> i32 {
    return 0;
}
