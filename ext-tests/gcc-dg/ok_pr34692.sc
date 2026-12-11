// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/pr34692.c
// tags: portable needs-cpp needs-libc c99
// skip: a dg-do compile test (dg-require-visibility) whose whole content is macro invocations (FOO/BAR/BAZ with stringize) interleaved with #pragma GCC visibility push(hidden)/pop directives, checked only by dg-final scan-hidden/scan-assembler checks on the resulting symbol visibility; SafeC has no preprocessor, no macros, no #pragma and no symbol-visibility directives, so no translatable content remains.
