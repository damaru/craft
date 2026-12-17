// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20030804-1.c
// tags: portable c89
// c-note: the ternary is sequenced through a2.
fn f(x: f64) -> f64 {
    var a2: f64 = -(1.0 - x);
    var b2: f64 = 0.0;
    if (x != 0.0) {
        b2 = a2;
    }
    return a2 + b2;
}
