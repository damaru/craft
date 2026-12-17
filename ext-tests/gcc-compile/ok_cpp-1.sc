// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/cpp-1.c
// tags: portable c89 needs-cpp
// c-note: the token-pasting definition #define foo/**/1 and the
// c-note: #if foo != 1 / #error guard are resolved by hand: foo is
// c-note: the constant 1, so the error branch is dropped. The file
// c-note: contains no other code.
const foo: i32 = 1;
