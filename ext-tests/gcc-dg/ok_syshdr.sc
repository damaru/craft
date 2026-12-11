// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/syshdr.c
// tags: portable needs-cpp c99
// c-note: dg-do preprocess; the test only checks that a warning in a system header is suppressed and one in a user header is not. SafeC has no preprocessor or system-header distinction, and the file contains no code, so the includes are dropped by hand. main added (preprocess-only file).
fn main() -> i32 {
    return 0;
}
