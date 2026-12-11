// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/embed-7.c
// tags: portable needs-cpp
// c-note: dg-do compile -fpreprocessed -fdirectives-only; the test
// embeds "embed-7.c" with limit(64) and expects the error
// "'gnu::base64' parameter required in preprocessed source"
// (dg-error). SafeC has no preprocessor and no #embed, so the embed
// is hand-expanded to the first 64 decimal byte values of
// embed-7.c itself; the preprocessed-source error has no SafeC
// counterpart and the array is translated as valid SafeC. main is
// added (compile-only C file, no main).
var c: [64]c_uchar = [47, 42, 32, 123, 32, 100, 103, 45, 100, 111, 32, 99, 111, 109, 112, 105, 108, 101, 32, 125, 32, 42, 47, 10, 47, 42, 32, 123, 32, 100, 103, 45, 111, 112, 116, 105, 111, 110, 115, 32, 34, 45, 102, 112, 114, 101, 112, 114, 111, 99, 101, 115, 115, 101, 100, 32, 45, 102, 100, 105, 114, 101, 99, 116];
fn main() -> i32 {
    return 0;
}
