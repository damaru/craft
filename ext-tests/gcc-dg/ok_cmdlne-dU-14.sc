// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/cmdlne-dU-14.c
// tags: portable needs-cpp
// c-note: dg-do preprocess -nostdinc -P -dU; hand-expanded: "#define A B"
// c-note: then the two bare A tokens each expand to B, with -dU dump
// c-note: "#define A B" between the first B output and the second. SafeC
// c-note: has no preprocessor, so only main remains (compile-only C
// c-note: file, no main originally).
fn main() -> i32 {
    return 0;
}
