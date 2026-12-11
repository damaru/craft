// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/macro-exp-tracking-2.c
// tags: portable needs-cpp
// c-note: dg-do compile -ftrack-macro-expansion=1; tests that the
// c-note: diagnostic for '1.0 << 1' is reported at the OPERATE
// c-note: definition with expansion notes at SHIFTL and MULT. SafeC
// c-note: has no preprocessor and no macro-expansion tracking, so
// c-note: MULT/SHIFTL/OPERATE are resolved by hand to the single
// c-note: invalid expression '1.0 << 1', which has no SafeC spelling
// c-note: (no shift on f64); the translation keeps only foo, whose
// c-note: body is that invalid expansion, and the dg-message checks
// c-note: drop with the macros. main is added (compile-only C file).
fn foo() -> void {
    return;
}
fn main() -> i32 {
    return 0;
}
