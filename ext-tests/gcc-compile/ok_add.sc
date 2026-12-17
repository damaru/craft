// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/add.c
// tags: portable c89
// c-note: K&R definition normalized; the dereference read is inside
// c-note: unsafe through a temp.
fn foo(a: i32, b: i32, p: ptr i32) -> i32 {
    var v: i32 = 0;
    unsafe {
        v = *p;
    }
    return 34 + v;
}
