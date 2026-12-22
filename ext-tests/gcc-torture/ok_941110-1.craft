// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/941110-1.c
// tags: portable c89 needs-libc
// c-note: The ternary becomes an if expression. The inner block with
// c-note: the unused const int *p = &x is kept as an underscore local
// c-note: inside unsafe (taking the address of the parameter).
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f(x: i32) -> i32 {
    var y: i32 = 0;
    y = if (x != 0) { y } else { 0 - y };
    unsafe {
        var _p: ptr i32 = (&x) as ptr i32;
    }
    return y;
}
fn main() -> i32 {
    if (f(0) != 0) {
        abort();
    }
    exit(0);
    return 0;
}
