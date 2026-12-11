// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/embed-17.c
// tags: portable needs-cpp c23
// c-note: dg-do compile -std=c23 -Wc11-c23-compat; the test checks
// __has_embed(__FILE__ limit(1)) == 1 (no #error) and embeds the first
// byte of __FILE__ into two ints, warning that '#embed' is a C23
// feature under the compat mode. SafeC has no preprocessor, no
// __has_embed and no #embed, so the #if is resolved by hand (dropped)
// and each embed hand-expands to 47 ('/'), the first byte of
// embed-17.c. The -Wc11-c23-compat warning has no SafeC counterpart.
// (__extension__ ...) is dropped as the identity. main is added
// (compile-only C file, no main).
var a: i32 = 47;
var b: i32 = 47;
fn main() -> i32 {
    return 0;
}
