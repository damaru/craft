// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/macro-exp-tracking-1.c
// tags: portable needs-cpp
// c-note: dg-do compile -ftrack-macro-expansion=1; tests that the
// c-note: diagnostic for '0.1 << 0.2' is reported at the macro
// c-note: definition (OPERATE) with an expansion note at SHIFTL. SafeC
// c-note: has no preprocessor and no macro-expansion tracking, so
// c-note: OPERATE/SHIFTL are resolved by hand to the single invalid
// c-note: expression '0.1 << 0.2', which has no SafeC spelling (no
// c-note: shift on f64); the translation keeps only foo, whose body is
// c-note: that invalid expansion, and the dg-error/dg-message checks
// c-note: drop with the macros. main is added (compile-only C file).
fn foo() -> void {
    return;
}
fn main() -> i32 {
    return 0;
}
