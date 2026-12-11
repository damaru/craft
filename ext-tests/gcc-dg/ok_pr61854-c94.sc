// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/pr61854-c94.c
// tags: portable needs-cpp c89
// c-note: dg-do preprocess -std=iso9899:199409; identical to
// c-note: pr61854-c90 (three // comment lines, the first is the
// c-note: dg-error "C++ style comments are not allowed in ISO C90",
// c-note: reported only once). SafeC // comments are always legal,
// c-note: so the lines stay comments; foo is kept as a void function.
// c-note: No main in C, none added.
fn foo() -> void {
    return;
}
