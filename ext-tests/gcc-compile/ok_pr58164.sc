// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr58164.c
// tags: portable c89 gcc-ext
// skip: computed goto (goto *&x through the address of a local,
// skip: requiring indirect jumps) in foo has no SafeC equivalent;
// skip: SafeC has no label-address values.
