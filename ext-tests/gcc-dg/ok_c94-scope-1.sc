// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/c94-scope-1.c
// tags: portable needs-cpp
// c-note: dg-do preprocess -std=iso9899:199409 -pedantic-errors; the
// c-note: test is "#define CONCAT(x, y) x ## y" followed by
// c-note: "CONCAT (:, :)" (dg-error "does not give a valid
// c-note: preprocessing token") and "CONCAT (::, >)" (:: is not a C94
// c-note: token, so pasting it with > is not diagnosed here). SafeC has
// c-note: no preprocessor, no ## token pasting and no :: token, so the
// c-note: macro is resolved by hand: ## of ':' and ':' yields '::',
// c-note: which is not a valid token and contributes no code; the
// c-note: second expansion likewise contributes nothing. Nothing
// c-note: translatable remains beyond an empty main (no C main).
fn main() -> i32 {
    return 0;
}
