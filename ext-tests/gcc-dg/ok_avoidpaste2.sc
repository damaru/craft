// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/avoidpaste2.c
// tags: portable needs-cpp
// skip: a dg-do preprocess test (-ansi) whose whole content is an empty macro use and two macro expansions checked only by dg-final scan-file on the preprocessed output: hand-resolved, EMPTY_WITH_LEADING_SPACE expands to nothing (no leading whitespace passed on), f(:,) expands to ": : : - > - >" and g(2, 2) to ":2: :22 22:"; no translatable SafeC content remains.
