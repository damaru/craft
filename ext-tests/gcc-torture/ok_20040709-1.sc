// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20040709-1.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// skip: dominated by C bit-field layout in 26 struct variants (random
// skip: bytes written through a char* over the struct, sizeof checks,
// skip: __builtin_classify_type and long double fields); SafeC structs
// skip: have no C bit-fields, so the layout under test cannot be
// skip: expressed.
