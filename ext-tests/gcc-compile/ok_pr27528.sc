// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr27528.c
// tags: portable c89 gcc-ext
// skip: dominated by asm volatile with "i"/"n"/"s" constant
// skip: constraints in insn1/insn2 and in foo, including under
// skip: #ifdef __OPTIMIZE__; those constraints on initializer
// skip: constants are the point of the test and SafeC has no
// skip: inline asm equivalent.
