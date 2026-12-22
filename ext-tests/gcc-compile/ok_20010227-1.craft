// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20010227-1.c
// tags: portable c89
// c-note: the address-inequality test on the two locals is kept as a
// c-note: bool snapshot (addresses taken as ptr f64 inside unsafe); the
// c-note: empty then-branch is an empty block.
fn foo() -> void {
    var a: f64 = 0.0;
    var b: f64 = a;
    var ne: bool = false;
    unsafe {
        ne = ((&a) as ptr f64) != ((&b) as ptr f64);
    }
    if (ne) {
    }
}