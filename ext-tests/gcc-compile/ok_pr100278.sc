// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr100278.c
// tags: portable c89 needs-cpp gcc-ext
// skip: register int b asm ("r5"/"eax") variables in both #if
// skip: branches have no SafeC equivalent (no register asm
// skip: variables); the plain volatile branch is only for other
// skip: targets, so the register variable under test is dropped.
