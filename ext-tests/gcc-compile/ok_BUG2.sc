// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/BUG2.c
// tags: portable c89
// c-note: K&R definition normalised; the dereference read is
// c-note: inside unsafe.
fn BUG2(p: ptr i32) -> i32 {
    var a: i32 = 0;
    var v: i32 = 0;
    unsafe {
        v = *p;
    }
    if (v == a) {
        return 0;
    } else {
        return 1;
    }
}
