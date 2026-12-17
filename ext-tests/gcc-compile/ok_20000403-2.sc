// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20000403-2.c
// tags: portable c89
// c-note: uninitialized tmp is zero-initialized.
fn foo() -> void {
    var tmp: c_longlong = 0;
    tmp = tmp >> 32;
}
