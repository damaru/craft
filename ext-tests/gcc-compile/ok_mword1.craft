// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/mword1.c
// tags: portable c89
// c-note: K&R definition normalised; both dereferences are
// c-note: sequenced inside unsafe.
fn foo(a: ptr i32, b: ptr i32) -> i32 {
    var x: i32 = 0;
    unsafe {
        *a = *b + 1;
        x = *b;
    }
    if (x != 0) {
        return 1;
    } else {
        return 0;
    }
}
