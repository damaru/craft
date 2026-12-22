// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20021001-1.c
// tags: portable c89 gcc-ext
// c-note: __builtin_isunordered(x, y) is rewritten as a NaN
// c-note: self-inequality test on each operand.
fn foo(x: f64, y: f64) -> i32 {
    if (x != x) {
        return 0;
    }
    if (y != y) {
        return 0;
    }
    return 1;
}
