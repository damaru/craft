// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/load8.c
// tags: portable c89
// c-note: the K&R definition gets an i32 return; the integer-to-pointer cast
// c-note: and the dereference are inside unsafe, short widened to i32.
fn foo() -> i32 {
    var r: i32 = 0;
    unsafe {
        r = (*((126 as usize) as ptr c_short)) as i32;
    }
    return r;
}
