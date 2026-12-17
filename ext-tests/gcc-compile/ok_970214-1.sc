// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/970214-1.c
// tags: portable c89 needs-cpp
// c-note: wchar_t is spelled c_long and the wide literal L'X' by its
// c-note: code 88 (SafeC has no wide character literals). The unused
// c-note: L macro is dropped; stddef.h types are primitives here.
const c: c_long = 88;
