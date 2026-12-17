// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/store0.c
// tags: portable c89
fn foo(p: ptr i32) -> void {
    unsafe {
        p[10 as usize] = 0;
    }
}