// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/ucnid-12-utf8.c
// tags: portable c99
// c-note: dg-do compile with -std=c99 -pedantic-errors; UCN/UTF-8 spelling identity resolved by hand: m1Á is defined (the #ifndef #error stays silent) and the function-like m2(Á) -> Á expands m2(0) to the bare identifier Á, which is not a declared object in SafeC, so only the i32 initializer is kept as 0 in place of the expansion.
var i: i32 = 0;
