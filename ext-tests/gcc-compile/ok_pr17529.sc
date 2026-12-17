// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr17529.c
// tags: portable c89 gcc-ext
// skip: inline asm volatile ("" :: "m" (*x)) in bar is the whole test
// skip: (it forces a memory load of *x); SafeC has no inline asm.
