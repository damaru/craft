// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/941025-1.c
// tags: portable c89 needs-libc
// c-note: The ternary becomes if/return; 0xdecadeL is 0xdecade as
// c-note: c_long.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f(x: c_long, y: c_long) -> c_long {
    if (x > (1 as c_long)) {
        return y;
    }
    return y & (1 as c_long);
}
fn main() -> i32 {
    if (f((2 as c_long), (0xdecade as c_long)) != (0xdecade as c_long)) {
        abort();
    }
    exit(0);
    return 0;
}
