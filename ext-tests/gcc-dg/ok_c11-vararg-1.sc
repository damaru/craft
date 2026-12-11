// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/c11-vararg-1.c
// tags: portable needs-cpp
// c-note: dg-do preprocess -std=c11 -pedantic-errors: #define M(X, ...) X
// with M(x) (no variadic argument, a dg-error in C11: "requires at least one
// argument") and M(x, y) (valid, expands to x). SafeC has no preprocessor and
// no macros, so the definition is dropped and each invocation is resolved by
// hand: M(x) and M(x, y) both expand to the bare token x, which has no
// declaration or statement to translate to. Nothing else remains, so the
// translation is empty and checks clean (compare ok_Wvariadic-3.sc, where the
// macro definitions are likewise dropped and nothing remains).
