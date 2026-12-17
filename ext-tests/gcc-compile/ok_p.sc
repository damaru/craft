// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/p.c
// tags: portable c89
// c-note: K&R definition normalised; the untyped a and b are
// c-note: implicit int and are cast to c_short for the stores.
// c-note: There is no return statement, so foo returns void.
// c-note: Both indexed stores are inside unsafe.
fn foo(a: i32, b: i32, p: ptr c_short) -> void {
    unsafe {
        p[0 as usize] = a as c_short;
        p[1 as usize] = b as c_short;
    }
}
