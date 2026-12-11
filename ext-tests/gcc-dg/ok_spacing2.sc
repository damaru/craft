// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/spacing2.c
// tags: portable needs-cpp
// skip: dg-do preprocess test whose whole content is #define EMPTY/foo and the two lines `a = EMPTY` / `foo..`, checked only by a dg-final scan-file that preprocessed output has no leading space before "bar.."; SafeC has no preprocessor and no scan-file, hand-expansion leaves only bare tokens with no declarations or statements, so nothing translatable remains.
