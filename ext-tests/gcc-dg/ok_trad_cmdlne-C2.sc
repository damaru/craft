// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/trad/cmdlne-C2.c
// tags: portable needs-cpp c99
// c-note: dg-do preprocess with -C -traditional-cpp; test only checks that comments are written to the preprocessed output (dg-final scan). SafeC has no preprocessor and comments are not output, so the -C option and the empty file are dropped by hand. main added (preprocess-only file).
fn main() -> i32 {
    return 0;
}
