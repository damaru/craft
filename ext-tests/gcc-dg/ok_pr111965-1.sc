// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/pr111965-1.c
// tags: portable needs-cpp c99
// c-note: dg-do preprocess (-fdebug-cpp) with dg-final scan-file for
// c-note: "P:<built-in>;F:<NULL>;" in the .i output; the only C
// c-note: content is "int x;", written out directly. The -fdebug-cpp
// c-note: scan has no SafeC form. main added (compile-only file).
var x: c_int = 0;
fn main() -> i32 {
    return 0;
}
