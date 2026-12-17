// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/vrp-5.c
// tags: portable c89 needs-libc
// c-note: the C function test is renamed test_fn (test is a SafeC
// c-note: keyword). 0x80000000 is composed as 32768*32768*2 in c_uint
// c-note: (literals above i32 max are rejected even cast to c_uint);
// c_uint arithmetic wraps, so x + x is 0 as in C. 0U becomes 0.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn test_fn(a: c_uint, b: c_uint) -> void {
    if (a < 5) {
        abort();
    }
    if (b < 5) {
        abort();
    }
    if ((a + b) != 0) {
        abort();
    }
}
fn main() -> i32 {
    var x: c_uint = (32768 as c_uint) * (32768 as c_uint) * (2 as c_uint);
    test_fn(x, x);
    exit(0);
    return 0;
}
