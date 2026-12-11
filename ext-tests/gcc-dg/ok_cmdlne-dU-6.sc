// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/cmdlne-dU-6.c
// tags: portable needs-cpp
// c-note: dg-do preprocess -nostdinc -P -dU; A is undefined at the first
// c-note: #ifdef (branch drops, dump "#undef A"), then "#define A" (empty
// c-note: replacement) makes the second #ifdef true (branch drops anyway,
// dump "#define A *"); SafeC has no preprocessor, so only main remains
// c-note: (compile-only C file, no main originally).
fn main() -> i32 {
    return 0;
}
