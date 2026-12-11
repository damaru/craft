// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/if-oppr.c
// tags: portable needs-cpp
// skip: dg-do preprocess test of preprocessor operator precedence; every #if either holds under correct C precedence (so its #error branch stays silent) or is a standalone "#if 2 << 0 + 1"-style probe whose pairing is done by the ok_arith-1.sc translation of the same arithmetic. SafeC has no preprocessor, so the precedence checks resolve away by hand and no translatable content remains beyond literal comparisons already covered in ok_arith-1.sc.
