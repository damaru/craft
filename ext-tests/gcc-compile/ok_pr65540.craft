// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr65540.c
// tags: portable c89
// c-note: long double maps to f64; there is no wider float type. The else-if
// c-note: chains are flattened.
fn func1(x: f64) -> f64 {
    if (x > 0.0) {
        return x;
    }
    if (x < 0.0) {
        return 0.0 - x;
    }
    return x;
}
fn func2(x: f64) -> f64 {
    if (x > 0.0) {
        return x;
    }
    if (x < 0.0) {
        return 0.0 - x;
    }
    return x;
}
