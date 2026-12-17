// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr56405.c
// tags: portable c89 gcc-ext
// skip: asm volatile ("" : "+m" (*(volatile unsigned short *)
// skip: 0x1001UL)) in foo is the whole test; SafeC has no inline
// skip: asm.
