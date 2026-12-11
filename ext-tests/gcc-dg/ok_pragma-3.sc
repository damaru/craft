// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/pragma-3.c
// tags: portable needs-cpp c99
// c-note: dg-do preprocess (-fopenmp); checks only that no line marker
// c-note: with a 3+ digit number precedes the multi-line #pragma omp
// c-note: expansion (dg-final scan-file-not). SafeC has no
// c-note: preprocessor, no #pragma and no OpenMP, so the pragma and
// c-note: its macro helpers are dropped by hand; foo's three unused
// c-note: locals are kept as zero-initialised vars. main added
// c-note: (preprocess-only file).
fn foo() -> void {
    var i1: i32 = 0;
    var j1: i32 = 0;
    var k1: i32 = 0;
}
fn main() -> i32 {
    return 0;
}
