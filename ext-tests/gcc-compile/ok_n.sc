// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/n.c
// tags: portable c89
// c-note: K&R definition normalised; there is no return
// c-note: statement, so the implicit-int return becomes void.
// c-note: The dereference store is inside unsafe.
fn char_autoincr(b1: ptr c_short, c: c_short) -> void {
    unsafe {
        *b1 = c;
    }
}
