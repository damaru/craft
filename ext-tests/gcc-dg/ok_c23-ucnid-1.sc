// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/c23-ucnid-1.c
// tags: portable needs-cpp
// skip: a dg-do preprocess test whose whole content is bare UCN tokens (\u00A8, A\u0300, \u00ffA\u0300, 0A\u0300, .1A\u0300) checked only for cpp "is not valid in an identifier" / "not in NFC" diagnostics (-std=c23 -pedantic-errors); no declarations, statements, or translatable SafeC content remains.
