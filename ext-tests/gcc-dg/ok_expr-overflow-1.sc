// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/expr-overflow-1.c
// tags: portable needs-cpp c99
// c-note: dg-do preprocess -std=c99; tests overflow warnings in
// c-note: preprocessor arithmetic over INTMAX_MIN/INTMAX_MAX/
// c-note: UINTMAX_MAX from <stdint.h>. SafeC has no preprocessor and
// c-note: no overflow diagnostics for #if expressions, and every #if
// c-note: here has an empty body, so nothing translatable remains
// c-note: beyond main. The wrapping cases (-1 - INTMAX_MIN,
// c-note: UINTMAX_MAX * UINTMAX_MAX, UINTMAX_MAX + INTMAX_MAX, etc.)
// c-note: were hand-evaluated; none select a branch with code.
fn main() -> i32 {
    return 0;
}
