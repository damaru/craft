// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/c99-pedantic.c
// tags: portable needs-cpp c99
// c-note: dg-do preprocess -std=c99 -pedantic; the whole test is the
// c-note: single conditional group "#if 1LL / #endif", which checks
// c-note: that no pedantic warning is issued for a long long constant
// c-note: in C99 mode. SafeC has no preprocessor, so the #if is
// c-note: resolved by hand: 1LL is nonzero, the group is taken, and it
// c-note: contributes no code. Nothing translatable remains beyond an
// c-note: empty main, which is added (no C main).
fn main() -> i32 {
    return 0;
}
