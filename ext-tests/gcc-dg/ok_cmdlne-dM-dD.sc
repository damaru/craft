// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/cmdlne-dM-dD.c
// tags: portable needs-cpp
// c-note: dg-do preprocess -dM -dD; "#define foo bar" and
// c-note: "#define funlike(like) fun like" are never invoked; -dM -dD
// c-note: gives the same output as plain -dD, checked by scanning .i for
// c-note: "#define foo bar" and for "variable". SafeC has no
// c-note: preprocessor or dump output, so the macro definitions drop;
// c-note: the real declaration "int variable;" is kept,
// c-note: zero-initialised. The C file is compile-only (no main
// c-note: originally), so none is added.
var variable: i32 = 0;
