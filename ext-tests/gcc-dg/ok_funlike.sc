// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/trad/funlike.c
// tags: portable needs-cpp
// c-note: dg-do preprocess (traditional cpp); tests that undefined
// c-note: names evaluate to zero (f not followed by '(' stays f = 0),
// c-note: macros after a funlike name expand (h "!= 0", so "#if f h"
// c-note: is 0 != 0, false), empty macros expand to nothing (i, so
// c-note: "#if f i" is 0, false), and a '(' produced by a macro
// c-note: expansion is not a funlike invocation (paren "(", so
// c-note: "#if f paren 6)" is a missing-binary-operator error). None
// c-note: of the #error guards fires; the macro-expanded-paren line is
// c-note: a dg-error with no SafeC counterpart. Hand-expanded (SafeC
// c-note: has no preprocessor); only main remains (compile-only C
// c-note: file, no main originally).
fn main() -> i32 {
    return 0;
}
