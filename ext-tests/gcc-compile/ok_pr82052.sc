// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr82052.c
// tags: portable c89 gcc-ext needs-libc needs-cpp
// skip: dominated by the 1-bit/4-bit bit-field struct l/t3 (f0: 1,
// skip: f7: 4) whose fields are read and written throughout fn11's
// skip: generated expressions and assignments; SafeC structs have no
// skip: C bit-fields, and the dg -fpermissive option's implicit
// skip: declarations are also part of the test.
