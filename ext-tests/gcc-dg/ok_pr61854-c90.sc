// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/pr61854-c90.c
// tags: portable needs-cpp c89
// c-note: dg-do preprocess -std=iso9899:1990; three // comment lines,
// c-note: the first is the dg-error "C++ style comments are not
// c-note: allowed in ISO C90" (reported only once, the other two are
// c-note: silent). SafeC // comments are always legal, so the three
// c-note: lines become ordinary SafeC comments; the only surviving
// c-note: content is foo, kept as a void function. No main in C.
fn foo() -> void {
    return;
}
