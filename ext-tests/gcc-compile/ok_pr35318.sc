// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr35318.c
// tags: portable c89 gcc-ext
// skip: the whole body is an inline asm volatile statement with
// skip: register constraints ("=r,r" outputs on x and y); there is no
// skip: SafeC equivalent for the register allocation it forces.
