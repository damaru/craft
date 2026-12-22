// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr36077.c
// tags: portable c89 needs-libc
// c-note: the divisor 0x80000001U is composed as 32768 * 65536 + 1
// c-note: in c_uint because literals above i32 range are rejected.
extern "C" {
    fn abort() -> void;
}
fn test_fn(x: c_uint) -> c_uint {
    var hi: c_uint = (32768 as c_uint) * (65536 as c_uint);
    var d: c_uint = hi + (1 as c_uint);
    var q1: c_uint = x / d;
    return q1 / (2 as c_uint);
}
fn main() -> i32 {
    if (test_fn(2 as c_uint) != (0 as c_uint)) {
        abort();
    }
    return 0;
}
