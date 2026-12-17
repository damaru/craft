// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr51246.c
// tags: portable c89
// c-note: the function named test is renamed tst (reserved name);
// c-note: the uninitialised int c is zero-initialised.
var a: i32 = 0;
var b: ptr i32 = null;
fn tst() -> void {
    while (true) {
        var c: i32 = 0;
        unsafe {
            a = c;
            b = (&c) as ptr i32;
        }
    }
}
