// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/pragma-pop_macro-1.c
// tags: portable needs-cpp c99
// c-note: dg-do preprocess; the push_macro line is commented out, so
// c-note: #undef X then #pragma pop_macro("X") pops an empty stack and
// c-note: X stays undefined, making the #ifdef X / #error body inert.
// c-note: SafeC has no preprocessor, #undef or #pragma, so every
// c-note: directive is dropped by hand and no code remains. main
// c-note: added (preprocess-only file).
fn main() -> i32 {
    return 0;
}
