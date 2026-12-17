// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20230630-2.c
// tags: portable c89 needs-libc gcc-ext
// skip: test depends on the exact C bit-field allocation layout of
// skip: struct S reversed by __attribute__((scalar_storage_order(
// skip: "big-endian"))) and on reading its first byte through a
// skip: char*; SafeC has no C bit-fields and no scalar_storage_order.
