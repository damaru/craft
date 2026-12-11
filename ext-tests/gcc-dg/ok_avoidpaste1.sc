// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/avoidpaste1.c
// tags: portable needs-cpp
// skip: a dg-do preprocess test (-ansi) whose whole content is two macro-expansion lines checked only by dg-final scan-file on the preprocessed output: hand-resolved, line 25 expands to ":: : : : : :^: 1.0e- 1" (g is empty, f(x) is x, tricky pastes to 1.0e- -1 so the trailing -1 stays separate) and line 26 to ": : : .. . 0 0 ." (:: split, __INCLUDE_LEVEL__ is 0); no translatable SafeC content remains.
