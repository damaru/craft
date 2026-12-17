// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr65014.c
// tags: portable c89 gcc-ext needs-cpp
// c-note: extern int x has no extern-data form (TI-43), so x is a defined
// c-note: var global. __INTPTR_TYPE__ maps to usize and the address is taken
// c-note: inside unsafe. Shift amounts are spelled in c_uint to match the
// c-note: shifted operand.
var x: i32 = 0;
fn foo(y: c_uint) -> c_uint {
    var addr: usize = 0;
    unsafe {
        addr = ((&x) as ptr i32) as usize;
    }
    var sh1: c_uint = addr as c_uint;
    var sh2: c_uint = (32 as c_uint) - sh1;
    var r: c_uint = (y << sh1) | (y >> sh2);
    return r;
}
