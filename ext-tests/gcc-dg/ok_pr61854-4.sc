// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/pr61854-4.c
// tags: portable needs-cpp c89
// c-note: dg-do preprocess -std=c89; the // line inside "#if 0" must
// c-note: not error, the // line inside "#if 1" is the dg-error
// c-note: "C++ style comments are not allowed in ISO C90" (reported
// c-note: only once). SafeC has no preprocessor and its // comments
// c-note: are always legal, so both comment lines become ordinary
// c-note: SafeC comments; the only surviving content is foo, kept as
// c-note: a void function. No main in C, none added.
fn foo() -> void {
    return;
}
