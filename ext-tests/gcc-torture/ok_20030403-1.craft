// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20030403-1.c
// tags: portable c89 needs-cpp needs-libc
// c-note: #include <limits.h> resolved by hand: INT_MAX is 2147483647;
// c-note: comparison converted to c_ulong explicitly.
extern "C" {
    fn abort() diverges;
}
fn main() -> i32 {
    var count: c_ulong = 8;
    if (count > (2147483647 as c_ulong)) {
        abort();
    }
    return 0;
}
