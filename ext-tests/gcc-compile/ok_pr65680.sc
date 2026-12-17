// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr65680.c
// tags: portable c99 gcc-ext
// skip: the test depends on a 1-bit bit-field struct with a
// skip: 100000000000000001-element array dimension and indexes near
// skip: 10^17; SafeC has no bit-fields and no equivalent layout,
// skip: and the huge dimension itself is the point of the test.
