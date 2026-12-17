// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20021015-1.c
// tags: portable c89 needs-libc
// c-note: K&R f() normalises to f(); the uninitialised x and y are
// c-note: zero-initialised.
extern "C" {
    fn g(x: ptr i32, y: ptr i32) -> i32;
}
fn f() -> void {
    var x: i32 = 0;
    var y: i32 = 0;
    var a: [4000]c_char = [0, ..];
    var r: i32 = g((&x) as ptr i32, (&y) as ptr i32);
    var t: i32 = x / y;
    x = t + x;
}
