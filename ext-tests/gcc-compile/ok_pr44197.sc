// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr44197.c
// tags: portable c89 needs-cpp gcc-ext
// skip: the file only declares __C_ctype_b with an __asm__ label,
// skip: __attribute__((visibility("hidden"))) and an
// skip: __attribute__((alias(...))) extern; SafeC has no equivalent
// skip: for asm labels, visibility or alias attributes.
