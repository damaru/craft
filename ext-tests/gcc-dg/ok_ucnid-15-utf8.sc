// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/ucnid-15-utf8.c
// tags: portable needs-cpp c99
// skip: a dg-do preprocess test (-std=c99 -dD) whose whole content is a single function-like `#define a(Á) x:Á:y:Á:z`, checked only by a dg-final scan-file for "#define a\\(Á\\) x:Á:y:Á:z" in the -dD output; SafeC has no preprocessor, macros or -dD mode, so nothing translatable remains.
