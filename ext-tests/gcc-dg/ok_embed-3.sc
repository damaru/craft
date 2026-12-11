// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/embed-3.c
// tags: portable needs-cpp c17
// c-note: dg-do compile -std=c17 -pedantic -Wall -W; the test checks
// __has_embed(__FILE__ limit(1)) == 1 (no #error) and embeds the first
// byte of __FILE__ into two ints, warning (dg-warning) that '#embed'
// before C23 is a GCC extension, while the (__extension__ ...) form
// is accepted silently. SafeC has no preprocessor, no __has_embed
// and no #embed, so the #if is resolved by hand (dropped) and each
// embed hand-expands to 47 ('/'), the first byte of embed-3.c. The
// pedantic warning has no SafeC counterpart. main is added
// (compile-only C file, no main).
var a: i32 = 47;
var b: i32 = 47;
fn main() -> i32 {
    return 0;
}
