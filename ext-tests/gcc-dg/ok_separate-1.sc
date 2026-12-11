// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/separate-1.c
// tags: portable needs-cpp
// skip: dg-do compile (-save-temps) test whose whole content is `int FOO( ), bar;` and `int baz FOO ;` with FOO defined empty, checked only by dg-error parse/syntax/expected diagnostics for error line numbers under separate preprocessing; SafeC has no preprocessor and no separate-preprocessing mode, and hand-expanding FOO() leaves `int ), bar;` / `int baz ;` (the latter with undeclared baz), so the diagnostic is the whole test and nothing translatable remains.
