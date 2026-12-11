// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/if-4.c
// tags: portable needs-cpp
// c-note: dg-do compile regression for the "+=" in #if diagnostic: the
// c-note: token name after the invalid operator must not print garbage.
// c-note: "#if 1 += 2" is dg-error ("is not valid") with no SafeC
// c-note: counterpart — SafeC has no preprocessor, and its checker
// c-note: rejects the invalid expression for unrelated reasons — so it
// c-note: is dropped by hand; the surviving file-scope declaration
// c-note: int foo; becomes a zero-initialized var.
var foo: i32 = 0;
