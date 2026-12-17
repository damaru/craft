// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20040409-1w.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: the -fwrapv flag is dropped: SafeC integer arithmetic already
// c-note: wraps modulo 2^n. INT_MIN is const IMIN as in 20040409-1;
// c-note: test is renamed ctest (test is a reserved identifier); the
// c-note: 16-bit INT_MAX block is dead here and dropped.
extern "C" {
    fn abort() -> void;
}
const IMIN: i32 = -2147483647 - 1;
fn test2(x: i32) -> i32 {
    return x + IMIN;
}
fn test3(x: i32) -> i32 {
    return x - IMIN;
}
fn test5(x: i32) -> i32 {
    var y: i32 = IMIN;
    return x + y;
}
fn test6(x: i32) -> i32 {
    var y: i32 = IMIN;
    return x - y;
}
fn ctest(a: i32, b: i32) -> void {
    if (test2(a) != b) {
        abort();
    }
    if (test3(a) != b) {
        abort();
    }
    if (test5(a) != b) {
        abort();
    }
    if (test6(a) != b) {
        abort();
    }
}
fn main() -> i32 {
    ctest(0, IMIN);
    ctest(IMIN, 0);
    ctest(0x12345678, IMIN + 0x12345678);
    ctest(IMIN + 0x12345678, 0x12345678);
    ctest(2147483647, 0 - 1);
    ctest(0 - 1, 2147483647);
    return 0;
}
