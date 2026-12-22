// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/m1.c
// tags: portable c89
// c-note: K&R definition normalised (p is ptr i32); the implicit-int return
// c-note: becomes void because it is unobserved.
fn foo(p: ptr i32) -> void {
    unsafe {
        *p = 1234;
    }
}
