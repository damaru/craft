// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/andsi.c
// tags: portable c89
// c-note: K&R definition normalized; the function value is cast via
// c-note: its address as ptr void inside unsafe.
fn foo() -> i32 {
    var r: i32 = 0;
    unsafe {
        r = ((&foo) as ptr void) as i32;
    }
    return r;
}
