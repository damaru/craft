// source: refs/c-testsuite/tests/single-exec/00139.c
// tags: portable c89 needs-cpp
// review: ok
// c-note: f(2) expands to 2*g, g expands to f, and the bare f is the
// variable, so the result is 2 * 0 = 0; SafeC has no macros, so the
// expansion is written out and the variable keeps the C name f
fn main() -> i32 {
    var f: i32 = 0;
    return 2 * f;
}