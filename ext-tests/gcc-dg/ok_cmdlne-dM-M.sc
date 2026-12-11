// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/cmdlne-dM-M.c
// tags: portable needs-cpp
// c-note: dg-do preprocess -dM -M; "#define foo bar" and
// c-note: "#define funlike(like) fun like" are never invoked; -dM dumps
// c-note: "#define foo bar" and -M adds the Makefile rule with
// c-note: dependencies, while "variable" must not appear (scan-file-not).
// c-note: SafeC has no preprocessor or Makefile-rule output, so the
// c-note: macro definitions drop; the real declaration "int variable;"
// c-note: is kept, zero-initialised. The C file is compile-only (no
// c-note: main originally), so none is added.
var variable: i32 = 0;
