// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/trad/defined.c
// tags: portable needs-cpp c99
// c-note: dg-do preprocess; test only checks the defined operator (including defined from macro expansion, in both bare and ( ) forms) via #if/#error. SafeC has no preprocessor, so every conditional and #error is resolved by hand: all branches pass, no code survives. main added (preprocess-only file).
fn main() -> i32 {
    return 0;
}
