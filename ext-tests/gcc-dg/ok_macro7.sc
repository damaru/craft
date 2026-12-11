// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/macro7.c
// tags: portable needs-cpp
// skip: dg-do preprocess test only: the whole file is "#define f(x) x" followed by bare "f" and "#define g" — a probe that a directive in a macro expansion is not an error; it has no declarations or executable content, and SafeC has no preprocessor, so nothing remains to translate.
