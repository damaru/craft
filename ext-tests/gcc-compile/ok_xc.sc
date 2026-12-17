// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/xc.c
// tags: portable c89
// c-note: K&R definition normalized (implicit int a, kept var because
// c-note: a++ assigns it); the *p read is inside unsafe.
fn foo(var a: i32, p: ptr i32) -> i32 {
    var b: i32 = 0;
    a += 1;
    unsafe {
        b = *p;
    }
    if (a != 0) {
        return 1;
    }
    return b;
}
