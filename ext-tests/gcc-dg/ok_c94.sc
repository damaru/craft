// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/c94.c
// tags: portable needs-cpp
// c-note: dg-do preprocess -std=iso9899:199409; the whole test is the
// c-note: single conditional group "#if 1LL / #endif", which checks
// c-note: that the preprocessor accepts a long long constant in C94
// c-note: mode (no warning expected). SafeC has no preprocessor, so
// c-note: the #if is resolved by hand: 1LL is nonzero, the group is
// c-note: taken, and it contributes no code. Nothing translatable
// c-note: remains beyond an empty main, which is added (no C main).
fn main() -> i32 {
    return 0;
}
