// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/bitfield-endian-1.c
// tags: portable c99 gcc-ext needs-cpp
// skip: __uint128_t 124/4-bit bit-fields under
// skip: __attribute__((scalar_storage_order("big-endian"))) have no
// skip: SafeC equivalent (no 128-bit type, no bit-field or scalar
// skip: storage order); that layout is the point of the test.
