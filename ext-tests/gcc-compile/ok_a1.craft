// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/a1.c
// tags: portable c89
// c-note: K&R definition normalized to typed parameters; a and the
// c-note: return type are implicit int in C, so a return 0 is added.
// c-note: Index writes are inside unsafe.
fn foo(a: i32, p: ptr i32) -> i32 {
    unsafe {
        p[0] = 85 * a;
        p[1] = -86 * a;
    }
    return 0;
}
