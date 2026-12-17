// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr123365.c
// tags: portable c89 gcc-ext
// skip: inline asm volatile ("" : "+r" ((long long[]) { 0 })) is the
// skip: only statement in foo; SafeC has no inline asm.
