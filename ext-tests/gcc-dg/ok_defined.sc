// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/defined.c
// tags: portable needs-cpp
// c-note: dg-do preprocess; tests the behaviour of the defined operator,
// c-note: including macros expanding into it (the dg-error "may not be
// c-note: portable" cases). Hand-expanded (SafeC has no preprocessor): in
// c-note: each pass Z is first undefined, so defined Z / defined(Z) is false
// c-note: and is_Z_defined is false (its #error does not fire); after
// c-note: #define Z, !defined Z / !defined(Z) is false and !is_Z_defined is
// c-note: false too (its #error does not fire). bad1 and bad2, like
// c-note: is_Z_defined, are true once Z is defined, so their !.. #error
// c-note: guards do not fire either. The #define defined line is itself an
// c-note: error in C. Only main remains (compile-only C file, no main).
fn main() -> i32 {
    return 0;
}
