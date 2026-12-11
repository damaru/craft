// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/line8.c
// tags: portable needs-cpp
// c-note: dg-do compile -pedantic-errors (PR 39646); the test checks that
// c-note: "" is not specially interpreted as "<stdin>" in a #line
// c-note: directive, via 'extern char z[sizeof __FILE__ == 1]'. SafeC has
// c-note: no preprocessor and no #line, so the directive is resolved by
// c-note: hand: __FILE__ is "", sizeof("") is 1, and z is a [1]c_char.
// c-note: The extern declarations become item-level vars. main is added
// c-note: (compile-only C file, no main).
var x: i32 = 0;
var z: [1]c_char = [0];
fn main() -> i32 {
    return 0;
}
