// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/embed-2.c
// tags: portable needs-cpp c17
// c-note: dg-do compile -std=c17 -pedantic-errors -Wall -W; the test
// checks __has_embed(__FILE__ limit(1)) == 1 (no #error) and expects
// an error "'#embed' before C23 is a GCC extension" (dg-error) for
// the bare embed, while the (__extension__ ...) form is accepted.
// SafeC has no preprocessor, no __has_embed and no #embed, so the #if
// is resolved by hand (dropped) and each embed hand-expands to 47
// ('/'), the first byte of embed-2.c. The pedantic-errors diagnostic
// has no SafeC counterpart. main is added (compile-only C file, no
// main).
var a: i32 = 47;
var b: i32 = 47;
fn main() -> i32 {
    return 0;
}
