// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/981001-3.c
// tags: portable c89 needs-cpp
// c-note: the token-pasting macros are resolved by hand in order:
// c-note: P(FLT,_MIN_EXP) first expands to FLT_MIN_EXP (-125) for f1,
// c-note: then FLT is redefined to DBL so the same paste gives
// c-note: DBL_MIN_EXP (-1021) for f2.
const f1: i32 = -125;
const f2: i32 = -1021;
