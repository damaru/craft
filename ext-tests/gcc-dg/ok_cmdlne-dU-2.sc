// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/cmdlne-dU-2.c
// tags: portable needs-cpp
// c-note: dg-do preprocess -nostdinc -P -dU; "#define A" (empty
// c-note: replacement list) makes the #ifdef A branch taken (empty
// c-note: anyway), and the only -dU dump line is "#define A *" (the *
// c-note: is cpp's spelling of an empty replacement list). SafeC has
// c-note: no preprocessor, so the expansion is recorded here and only
// c-note: main remains (compile-only C file, no main originally).
fn main() -> i32 {
    return 0;
}
