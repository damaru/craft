// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/pr29612-2.c
// tags: portable needs-cpp needs-libc c99
// skip: a dg-do preprocess test (-Wtraditional) whose whole content is three "#if 1U / #endif" groups (one in a system header) separated by #line markers, checked only by dg-warning diagnostics that traditional C rejects the U suffix; SafeC has no preprocessor, no #if directives, no #line markers and no traditional mode, and the groups resolve by hand to nothing, so no translatable content remains.
