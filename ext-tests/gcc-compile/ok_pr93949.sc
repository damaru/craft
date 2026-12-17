// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr93949.c
// tags: portable c89 gcc-ext
// c-note: the register storage class is dropped (no SafeC
// c-note: equivalent); the array keeps its C initialiser.
fn foo() -> void {
    var d: [3]f64 = [0.0, 1.0, 2.0];
}
