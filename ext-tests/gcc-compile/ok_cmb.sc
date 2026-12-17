// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/cmb.c
// tags: portable c89
// c-note: K&R definition normalised (short -> c_short, short * ->
// c-note: ptr c_short). The *p2 dereference is inside unsafe. The dg
// c-note: line is dropped.
fn foo(p1: c_short, p2: ptr c_short) -> i32 {
    var v: c_short = 0;
    unsafe {
        v = *p2;
    }
    return (p1 as i32) + (v as i32);
}
