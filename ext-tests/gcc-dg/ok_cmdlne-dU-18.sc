// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/cmdlne-dU-18.c
// tags: portable needs-cpp
// c-note: dg-do preprocess -nostdinc -P -dU; hand-expanded: "#define A 1"
// c-note: then "x A y" expands to "x 1 y", with -dU dump "#define A 1"
// c-note: after it. SafeC has no preprocessor, so the token line drops
// c-note: and only main remains (compile-only C file, no main
// c-note: originally).
fn main() -> i32 {
    return 0;
}
