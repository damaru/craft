// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/pr61854-3.c
// tags: portable needs-cpp c89
// c-note: dg-do preprocess -std=c89; hand-expanded
// c-note: #include "pr61854-3.h": the header is "#pragma GCC
// c-note: system_header" followed by three // comment lines (X, Y, Z),
// c-note: which in c89 produce a "C++ style comments are not allowed
// c-note: in ISO C90" diagnostic (the regression is about where it is
// c-note: reported, cf. pr61854-4/-c90). The pragma and comments have
// c-note: no SafeC content; the only C token left is "int i;".
var i: c_int = 0;
fn main() -> i32 {
    return 0;
}
