// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/pr61854-8.c
// tags: portable needs-cpp c89
// c-note: dg-do compile -std=gnu89 -pedantic -w; the // comment line
// c-note: is legal in gnu89 (the dg-bogus lines assert no "C++ style
// c-note: comments" diagnostic appears). SafeC // comments are legal
// c-note: too, so the comment stays a comment and main is verbatim.
fn main() -> i32 {
    return 0;
}
