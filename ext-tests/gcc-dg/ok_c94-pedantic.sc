// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/c94-pedantic.c
// tags: portable needs-cpp
// c-note: dg-do preprocess -std=iso9899:199409 -pedantic; the whole test
// c-note: is the single conditional group "#if 1LL / #endif" with a
// c-note: dg-warning expecting the "long long" pedantic warning in C94
// c-note: mode. SafeC has no preprocessor and no pedantic warnings, so
// c-note: the #if is resolved by hand: 1LL is nonzero, the group is
// c-note: taken, and it contributes no code. Nothing translatable
// c-note: remains beyond an empty main, which is added (no C main).
fn main() -> i32 {
    return 0;
}
