// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/20020927-1.c
// tags: portable needs-cpp
// skip: dg-do preprocess buffer-overflow regression in token stringification (PR preprocessor/8055). The whole file is "#define S(x) #x" followed by S() applied to a huge multi-kilobyte digit string (buffer filler), sixteen empty S() calls, and two S(abcdefghijklmnopqrstuvwxyz) calls; hand-expanded these are bare string literals with no declarations, statements or output, so no translatable SafeC content remains.
