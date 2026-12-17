// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr23135.c
// tags: portable c89 needs-libc gcc-ext
// skip: dominated by the GCC vector_size(8) vecint type and vector
// skip: arithmetic (+, *, /, &, |, ^, unary - and ~ on vectors) plus a
// skip: union overlay of the vector with siint[2]; SafeC has no vector
// skip: types, and a scalar pair rewrite would not be this test.
