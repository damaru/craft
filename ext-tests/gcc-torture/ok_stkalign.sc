// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/stkalign.c
// tags: portable c89 needs-libc gcc-ext
// skip: relies on an inline asm barrier, __alignof__ and an aligned(64)
// skip: static struct to observe stack alignment; SafeC has no asm or
// skip: __alignof__ equivalent and the alignment is the point of the test.
