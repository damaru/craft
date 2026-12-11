// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/macro11.c
// tags: portable needs-cpp
// skip: dg-do preprocess test only: the whole file is #define/#undef/#if/#error probes on the self-referring macro optimisation (foo is redefined to 1, so the #error is not taken); it has no declarations or executable content, and SafeC has no preprocessor, so nothing remains to translate.
