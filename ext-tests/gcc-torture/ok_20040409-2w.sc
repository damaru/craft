// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20040409-2w.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: -fwrapv dropped (SafeC wraps); INT_MIN is const IMIN; large
// c-note: literals built from IMIN/-4661 (E313); test renamed ctest
// c-note: (reserved identifier); 16-bit block dropped as dead here.
extern "C" {
    fn abort() -> void;
}
const IMIN: i32 = -2147483647 - 1;
fn test3(x: i32) -> i32 {
    return (x + IMIN) ^ 4660;
}
fn test4(x: i32) -> i32 {
    return (x ^ 4660) + IMIN;
}
fn test5(x: i32) -> i32 {
    return (x - IMIN) ^ 4660;
}
fn test6(x: i32) -> i32 {
    return (x ^ 4660) - IMIN;
}
fn test9(x: i32) -> i32 {
    var y: i32 = IMIN;
    var z: i32 = 4660;
    return (x + y) ^ z;
}
fn test10(x: i32) -> i32 {
    var y: i32 = 4660;
    var z: i32 = IMIN;
    return (x ^ y) + z;
}
fn test11(x: i32) -> i32 {
    var y: i32 = IMIN;
    var z: i32 = 4660;
    return (x - y) ^ z;
}
fn test12(x: i32) -> i32 {
    var y: i32 = 4660;
    var z: i32 = IMIN;
    return (x ^ y) - z;
}
fn ctest(a: i32, b: i32) -> void {
    if (test3(a) != b) {
        abort();
    }
    if (test4(a) != b) {
        abort();
    }
    if (test5(a) != b) {
        abort();
    }
    if (test6(a) != b) {
        abort();
    }
    if (test9(a) != b) {
        abort();
    }
    if (test10(a) != b) {
        abort();
    }
    if (test11(a) != b) {
        abort();
    }
    if (test12(a) != b) {
        abort();
    }
}
fn main() -> i32 {
    ctest(0, IMIN + 4660);
    ctest(4660, IMIN);
    ctest(IMIN, 4660);
    ctest(IMIN + 4660, 0);
    ctest(2147483647, 0 - 4661);
    ctest(0 - 1, 2147483647 - 4660);
    return 0;
}
