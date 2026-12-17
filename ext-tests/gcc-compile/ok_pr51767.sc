// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr51767.c
// tags: portable c89 gcc-ext
// skip: inline asm goto with register/memory operands dominates
// skip: foo (asm goto ("" : : "r" (x), "r" (y) : "memory" : lab));
// skip: SafeC has no inline asm.
