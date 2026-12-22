// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/andok.c
// tags: portable c89
// c-note: K&R definition normalized; both index writes are inside
// c-note: unsafe.
fn foo(a: i32, b: i32, p: ptr i32) -> void {
    unsafe {
        p[1] = a & 0xfff0000;
        p[2] = b & 0xfff0000;
    }
}
