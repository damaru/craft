// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/csebug.c
// tags: portable c89
// c-note: K&R definition normalised to typed parameters (short ->
// c-note: c_short). The *p1 dereference is inside unsafe.
fn reg0indreg1(r0: c_short, p1: ptr c_short) -> i32 {
    var v: c_short = 0;
    unsafe {
        v = *p1;
    }
    return (r0 as i32) + (v as i32);
}
