// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/bugc.c
// tags: portable c89
// c-note: K&R definition normalised to typed parameters (short ->
// c-note: c_short); returning r0 promotes it to i32.
fn reg0indreg1(r0: c_short, p1: ptr c_short) -> i32 {
    return r0 as i32;
}
