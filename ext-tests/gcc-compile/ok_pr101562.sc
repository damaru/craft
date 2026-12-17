// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr101562.c
// tags: portable c89 gcc-ext
// skip: relies on out-of-bounds access x[1] of a one-element
// skip: array and on a short type-punning write through
// skip: (short *)&x[0]; this undefined behaviour has no SafeC
// skip: equivalent.
