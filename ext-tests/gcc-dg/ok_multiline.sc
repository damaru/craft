// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/multiline.c
// tags: portable needs-cpp
// skip: a dg-do preprocess test (-nostdinc -C) whose whole content is two bare multi-line string literals ("line 1...line 4" and L"line 1...line 4") after a multi-line /* */ comment, checked only by dg-warning "missing term" diagnostics and a dg-final scan-file-not that the preprocessed output has no blank line; SafeC strings cannot span lines, there are no declarations or statements, and SafeC has no preprocessor, so no translatable content remains.
