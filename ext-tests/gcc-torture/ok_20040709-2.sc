// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20040709-2.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// skip: dominated by C bit-field layout in 26 packed struct variants
// skip: (__attribute__((packed)) pck structs, random bytes written
// skip: through a char* over the struct, __builtin_classify_type and
// skip: long double fields); SafeC has no C bit-fields or packed
// skip: layout, so the layout under test cannot be expressed.
