// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr88739.c
// tags: portable c89 needs-libc gcc-ext needs-cpp
// skip: depends on the exact C bit-field allocation layout of the
// skip: 30/2-bit fields d/e in struct A overlaid in union U (reading
// skip: the packed word back through g[3], h[6] and h[7]); SafeC
// skip: structs have no C bit-fields and no equivalent layout.
