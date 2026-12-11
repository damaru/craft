// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/c90-scope-1.c
// tags: portable needs-cpp
// c-note: dg-do preprocess -std=c90 -pedantic-errors; the whole test is
// c-note: "#define CONCAT(x, y) x ## y" followed by "CONCAT (:, :)", with
// c-note: a dg-error expecting "does not give a valid preprocessing
// c-note: token" (the :: scope token is not C90). SafeC has no
// c-note: preprocessor, no ## token pasting and no :: token, so the
// c-note: macro is resolved by hand: ## of ':' and ':' yields '::',
// c-note: which is not a valid token and contributes no code. Nothing
// c-note: translatable remains beyond an empty main (no C main).
fn main() -> i32 {
    return 0;
}
