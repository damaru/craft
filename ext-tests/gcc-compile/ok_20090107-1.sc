// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20090107-1.c
// tags: portable c89 gcc-ext
// skip: __attribute__((packed)) on struct a and struct b is the
// skip: point of the test (forming the address of the packed
// skip: doubleword seq at an unaligned offset in the 5460-element
// skip: array); SafeC structs have no packed layout equivalent.
