// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/pr71681-1.c
// tags: portable needs-cpp c99
// skip: dg-do preprocess -remap test; a/t1.h remaps to a/t_1.h which contains only a comment; no C code remains
fn main() -> i32 {
    return 0;
}
