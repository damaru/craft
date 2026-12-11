// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/pr101638.c
// tags: portable needs-cpp
// skip: a dg-do preprocess test (-Wtraditional) whose whole content is "#define foo(attr) __has_attribute(attr)" and "#if foo(__deprecated__)" / "#endif" with an empty body, checked only by the traditional-cpp handling of __has_attribute in #if; there is no translatable SafeC content.
