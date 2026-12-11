// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/pr23827_c90_neg.c
// tags: portable needs-cpp needs-libc c99
// skip: a dg-do compile test (-std=c90 -pedantic-errors) whose whole content is "double x = 0x3.1415babep0;" checked only by a dg-error that the C99 hexadecimal floating constant is rejected in C90; SafeC has no C90 mode and its checker rejects the hex-float literal itself (E101), so the diagnostic is the whole test and no translatable content remains.
