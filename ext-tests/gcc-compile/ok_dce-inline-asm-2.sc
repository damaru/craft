// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/dce-inline-asm-2.c
// tags: portable c89 gcc-ext
// skip: inline asm with an =X output operand (and a memory clobber) and
// skip: dominate the test (the ICE was in removing the builtin_unreachable
// skip: branch with the asm VDEF); SafeC has no inline asm or unreachable
// skip: builtin equivalent.
