// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/dce-inline-asm-1.c
// tags: portable c89 gcc-ext
// skip: dominated by inline asm (asm("" : "=X" (t1) : : "memory"))
// skip: whose output operand and memory clobber are the point of
// skip: the PR 108684 dead-store-elimination test; SafeC has no
// skip: inline asm equivalent.
