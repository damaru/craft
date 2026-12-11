// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/pr33466.c
// tags: portable needs-cpp needs-libc c99
// skip: a dg-do compile test (-std=gnu99) whose whole content is 57 file-scope "long double" declarations with invalid floating suffixes (0.5rh, 0.5rl, 0.5rll, ... 0.5idd), each checked only by a dg-error "invalid suffix"; SafeC has no long double type and its checker rejects those literal forms for unrelated reasons, so the diagnostics are the whole test and no translatable content remains.
