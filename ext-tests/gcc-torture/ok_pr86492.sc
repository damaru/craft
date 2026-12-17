// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr86492.c
// tags: portable c89 needs-libc gcc-ext needs-cpp
// skip: depends on the exact C bit-field allocation layout of the
// skip: 12/4/16-bit fields in struct S inside union U (packing
// skip: f.c/f.b into u.r, reading f.a/f.b/f.c back from u.r, and
// skip: sizeof(u.r) == sizeof(u.f)); SafeC structs have no C
// skip: bit-fields and no equivalent layout control.
