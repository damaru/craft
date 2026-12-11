// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/very-long-comment.c
// tags: portable needs-cpp needs-libc c99
// c-note: PR20907 very long comment and -Wall dg-options dropped; #warning dropped (no SafeC preprocessor); __LINE__ resolved by hand to original line 12 in the format string; #include resolved to cinclude stdio
use io = cinclude("stdio.h");

fn main() -> c_int {
    io.printf("This is line %d\n", 12);
    return 0;
}
