// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20040409-3w.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: -fwrapv dropped (SafeC wraps); INT_MIN is const IMIN; large
// c-note: expected values written as ~ expressions (E313); test renamed
// c-note: ctest (reserved identifier); 16-bit block dropped as dead.
extern "C" {
    fn abort() -> void;
}
const IMIN: i32 = -2147483647 - 1;
fn test2(x: i32) -> i32 {
    return ~(x + IMIN);
}
fn test3(x: i32) -> i32 {
    return ~(x - IMIN);
}
fn test5(x: i32) -> i32 {
    var y: i32 = IMIN;
    return ~(x + y);
}
fn test6(x: i32) -> i32 {
    var y: i32 = IMIN;
    return ~(x - y);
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
    ctest(0, 2147483647);
    ctest(IMIN, 0 - 1);
    ctest(0x12345678, ~(0x12345678 ^ IMIN));
    ctest(IMIN + 0x12345678, ~((IMIN + 0x12345678) ^ IMIN));
    ctest(2147483647, 0);
    ctest(0 - 1, IMIN);
    return 0;
}
