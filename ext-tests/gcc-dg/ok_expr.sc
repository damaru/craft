// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/expr.c
// tags: portable needs-cpp
// c-note: dg-do preprocess; tests that the signedness of the ?: operator
// c-note: in #if expressions gets the unsignedness transfer right,
// c-note: including 0/0u cases. SafeC has no preprocessor and no
// c-note: #if signedness warnings, and every #if here guards only an
// c-note: #error that does not fire (each condition, e.g.
// c-note: (1 ? -2 : 0+1U) < 0 converted to the common unsigned type,
// c-note: is false). Nothing translatable remains beyond main.
fn main() -> i32 {
    return 0;
}
