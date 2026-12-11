// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/pr111965-2.c
// tags: portable needs-cpp c99
// c-note: dg-do preprocess (-fdebug-cpp -fno-debug-cpp) with
// c-note: dg-final scan-file-not for "P:<built-in>;F:<NULL>;" in
// c-note: the .i output; the only C content is "int x;", written
// c-note: out directly. The -fdebug-cpp scan has no SafeC form.
// c-note: main added (compile-only file).
var x: c_int = 0;
fn main() -> i32 {
    return 0;
}
