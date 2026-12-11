// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/trad/assert3.c
// tags: portable needs-cpp c99
// c-note: dg-do preprocess; test only checks -A command-line #assert syntax via a guarded #error. SafeC has no preprocessor, no -A option and no #assert, so the directive is dropped by hand. main added (preprocess-only file).
fn main() -> i32 {
    return 0;
}
