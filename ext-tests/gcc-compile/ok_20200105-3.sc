// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20200105-3.c
// tags: portable c89 gcc-ext
// skip: depends on C bit-field allocation layout: a struct of three
// skip: 1-bit fields is overlaid on a single char byte via a cast and
// skip: left=1 is read back through the byte; SafeC has no C bit-fields.
