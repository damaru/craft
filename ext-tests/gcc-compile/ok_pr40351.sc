// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr40351.c
// tags: portable c89 gcc-ext
// skip: the packed bit-field struct (8/1/1/15/8 bits, __attribute__
// skip: ((packed))) is overlaid on w1/w2 through a union with an
// skip: anonymous struct; that bit-field allocation layout and union
// skip: punning are the point, and SafeC has no C bit-fields.
