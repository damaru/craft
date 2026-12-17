// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20010423-1.c
// tags: portable c99
// c-note: the function named fn is renamed fn_v (fn is a reserved word);
// c-note: the ternary to bool becomes a comparison; globals are in unsafe.
var x: bool = false;
var y: c_uchar = 0;
fn fn_v() -> void {
    unsafe {
        x = ((y & (1 as c_uchar)) != (0 as c_uchar));
    }
}