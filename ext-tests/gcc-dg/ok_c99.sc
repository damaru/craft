// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/c99.c
// tags: portable needs-cpp c99
// c-note: dg-do preprocess -std=c99; the whole test is the single
// c-note: conditional group "#if 1LL / #endif", which checks that the
// c-note: preprocessor accepts a long long constant in C99 mode
// c-note: (no warning expected). SafeC has no preprocessor, so the #if is
// c-note: resolved by hand: 1LL is nonzero, the group is taken, and it
// c-note: contributes no code. Nothing translatable remains beyond an
// c-note: empty main, which is added (the C file has no main).
fn main() -> i32 {
    return 0;
}
