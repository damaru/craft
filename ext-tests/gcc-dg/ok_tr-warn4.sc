// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/tr-warn4.c
// tags: portable needs-cpp c99
// c-note: dg-do preprocess; test only checks -Wtraditional warnings on integer suffixes and their suppression in system headers. SafeC has no preprocessor or traditional mode, so the directives are dropped by hand. main added (preprocess-only file).
fn main() -> i32 {
    return 0;
}
