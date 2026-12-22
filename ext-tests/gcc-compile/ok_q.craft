// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/q.c
// tags: portable c89
// c-note: unsigned short parameters promote to int in the C sum;
// c-note: the unsigned return type is c_uint.
fn reg0indreg1(r0: c_ushort, p1: c_ushort) -> c_uint {
    return ((r0 as i32) + (p1 as i32)) as c_uint;
}
