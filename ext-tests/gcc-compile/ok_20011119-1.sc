// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20011119-1.c
// tags: portable c89 needs-cpp gcc-ext
// skip: the test is whether __attribute__((weak, alias("xxx"))) and the
// skip: __asm__(ASMNAME("xxx")) label make foo a weak alias of xxx
// skip: (dg-require-weak/alias, -fgnu89-inline); SafeC has no alias or
// skip: asm-name equivalent.
