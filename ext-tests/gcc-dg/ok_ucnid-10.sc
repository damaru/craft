// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/ucnid-10.c
// tags: portable c99
// c-note: dg-do compile with -std=c99; UCN in a pp-number (0\u00c0) resolved by hand: a(x) -> b(x) -> 0, with p expanding to ) so a(0\u00c0.p) is a(0\u00c0.)() i.e. 0(); hand-expanded to the i32 initializer 0.
var c: i32 = 0;
