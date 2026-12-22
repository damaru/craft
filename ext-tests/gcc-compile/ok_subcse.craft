// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/subcse.c
// tags: portable c89
// c-note: K&R definition normalized (implicit int a, b and
// c-note: return); the two p[i] stores are inside unsafe.
fn foo(a: i32, b: i32, p: ptr i32) -> void {
    unsafe {
        p[0 as usize] = 1230 - a;
        p[1 as usize] = 1230 - b;
    }
}
