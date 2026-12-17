// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/vrp-4.c
// tags: portable c89 needs-libc
// c-note: the C function test is renamed test_fn (test is a SafeC
// c-note: keyword); the local c is zero-initialised.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn test_fn(x: i32, y: i32) -> void {
    var c: i32 = 0;
    if (x == 1) {
        abort();
    }
    if (y == 1) {
        abort();
    }
    c = x / y;
    if (c != 1) {
        abort();
    }
}
fn main() -> i32 {
    test_fn(2, 2);
    exit(0);
    return 0;
}
