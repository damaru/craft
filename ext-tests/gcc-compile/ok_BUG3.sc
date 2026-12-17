// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/BUG3.c
// tags: portable c89
// c-note: K&R definition normalised; the dereference read is
// c-note: inside unsafe and the c_char value is widened to i32 for
// c-note: the comparison with the int local, as in C.
fn BUG2(p: ptr c_char) -> i32 {
    var a: i32 = 0;
    var v: c_char = 0;
    unsafe {
        v = *p;
    }
    if ((v as i32) == a) {
        return 0;
    } else {
        return 1;
    }
}
