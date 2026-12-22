// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/960218-1.c
// tags: portable c89 needs-libc
// c-note: K&R/implicit-int definitions normalized to typed params and
// c-note: i32 returns; f falls off the end in C and its result is
// c-note: unused, so it returns 0. abort/exit are declared in an
// c-note: extern block (the C file relies on -fpermissive). Writing
// c-note: the gl global is inside unsafe.
var gl: i32 = 0;
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn g(x: i32) -> i32 {
    unsafe {
        gl = x;
    }
    return 0;
}
fn f(x: i32) -> i32 {
    var a: i32 = ~x;
    while (a != 0) {
        a = g(a);
    }
    return 0;
}
fn main() -> i32 {
    var v: i32 = 0;
    f(3);
    unsafe {
        v = gl;
    }
    if (v != -4) {
        abort();
    }
    exit(0);
    return 0;
}
