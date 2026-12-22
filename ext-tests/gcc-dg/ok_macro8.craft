// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/macro8.c
// tags: portable needs-cpp c99
// c-note: dg-do compile with -std=gnu89; hand-expanded empty-varargs cases:
// c-note: TEST_WORSE() -> (5,) comma-expr 5; TEST_BAD(5) -> (2,(5),) comma-expr 5, then add(...) -> 7.
extern "C" {
    fn abort() -> void;
}
fn add(a: i32, b: i32) -> i32 {
    return a + b;
}
fn main() -> i32 {
    if (5 != 5) {
        abort();
    }
    if (add(2, 5) != 7) {
        abort();
    }
    return 0;
}
