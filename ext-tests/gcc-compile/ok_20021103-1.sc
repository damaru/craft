// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20021103-1.c
// tags: portable c89
// c-note: the uninitialised d2 is zero-initialised.
fn foo() -> void {
    var d1: f64 = 3.14159;
    var d2: f64 = 0.0;
    if (((&d2) as ptr f64) == ((&d1) as ptr f64)) {
    }
}
