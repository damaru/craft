// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/include2.c
// tags: portable needs-cpp
// skip: dg-do preprocess test whose whole content is the single line '#include <silly\>>' plus dg-error expectations ("extra tokens", "silly", "terminated"); it checks only that cpplib does not treat backslash as escaping the terminating '>' of an include name. SafeC has no preprocessor or #include directive, so no translatable content remains.
