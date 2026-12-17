// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/set386.c
// tags: portable c89
// c-note: K&R int *p parameter, default int a; implicit int
// c-note: return falls off with 0.
fn foo(a: i32, p: ptr i32) -> i32 {
    unsafe {
        *p = (a > 0) as i32;
    }
    return 0;
}
