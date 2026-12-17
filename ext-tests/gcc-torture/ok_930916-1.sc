// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/930916-1.c
// tags: portable c89 needs-libc
// c-note: ~0 in unsigned becomes (0 as c_uint) - 1; K&R f(unsigned)
// c-note: normalized to (c_uint); the (int) cast is an explicit as i32.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f(n: c_uint) -> void {
    if ((n as i32) >= 0) {
        abort();
    }
}
fn main() -> i32 {
    var x: c_uint = (0 as c_uint) - (1 as c_uint);
    f(x);
    exit(0);
    return 0;
}
