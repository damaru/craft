// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/shm.c
// tags: portable c89
fn foo(p: ptr i32) -> i32 {
    var a: i32 = 0;
    unsafe {
        a = *p;
    }
    return a >> 24;
}
