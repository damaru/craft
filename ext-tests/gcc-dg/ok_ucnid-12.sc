// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/ucnid-12.c
// tags: portable c99
// c-note: dg-do compile with -std=c99 -pedantic-errors; UCN spelling-case identity resolved by hand: m1\u00C1 is defined (the #ifndef #error stays silent) and the function-like m2(\u00c1) -> \u00C1 expands m2(0) to the bare identifier \u00C1, which is not a declared object in SafeC, so only the i32 initializer is kept as 0 in place of the expansion.
var i: i32 = 0;
