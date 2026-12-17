// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr36321.c
// tags: portable c89 needs-libc gcc-ext
// skip: dominated by __builtin_alloca(0) and __builtin_alloca(len*3)
// skip: with a pointer-difference check on the two allocations;
// skip: SafeC has no __builtin_alloca equivalent and the alloca
// skip: layout/alignment is the observable point of the test.
