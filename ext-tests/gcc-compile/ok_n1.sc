// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/n1.c
// tags: portable c89
// c-note: K&R definition normalised; the (int) -a cast is
// c-note: sequenced through a c_longlong temporary.
fn foo(a: c_longlong, p: ptr i32) -> i32 {
    var na: c_longlong = -a;
    var b: i32 = na as i32;
    if (b > 32) {
        return 1;
    } else {
        return 0;
    }
}
