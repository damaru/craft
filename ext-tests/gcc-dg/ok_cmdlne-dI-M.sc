// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/cmdlne-dI-M.c
// tags: portable needs-cpp
// c-note: dg-do preprocess -dI -M; "#define foo bar" and
// c-note: "#define funlike(like) fun like" are never invoked and the
// c-note: #include of cmdlne-dI-M.h inlines "#define baz baz" and
// c-note: "int othervar;" by hand; -dI -M prints just the Makefile rule
// c-note: with dependencies (scan-file-not for "#define foo bar" and for
// c-note: "variable"), which has no SafeC counterpart. The two real
// c-note: declarations are kept: othervar from the header and variable.
// c-note: SafeC has no preprocessor, so the macro definitions drop; the
// c-note: C file is compile-only (no main originally), so none is
// c-note: added beyond the declarations.
var othervar: i32 = 0;
var variable: i32 = 0;
