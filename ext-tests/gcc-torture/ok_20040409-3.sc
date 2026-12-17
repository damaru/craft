// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20040409-3.c
// tags: portable c89 needs-libc needs-cpp
// c-note: INT_MIN is const IMIN and (unsigned)INT_MIN is IMINU; large
// c-note: expected values are written as the ~ expressions C computes
// c-note: (E313 on the hex literals); test renamed ctest (reserved);
// c-note: 16-bit block dropped as dead on this target.
extern "C" {
    fn abort() -> void;
}
const IMIN: i32 = -2147483647 - 1;
const IMINU: c_uint = IMIN as c_uint;
fn test1(x: i32) -> i32 {
    return ~(x ^ IMIN);
}
fn test1u(x: c_uint) -> c_uint {
    return ~(x ^ IMINU);
}
fn test2u(x: c_uint) -> c_uint {
    return ~(x + IMINU);
}
fn test3u(x: c_uint) -> c_uint {
    return ~(x - IMINU);
}
fn test4(x: i32) -> i32 {
    var y: i32 = IMIN;
    return ~(x ^ y);
}
fn test4u(x: c_uint) -> c_uint {
    var y: c_uint = IMINU;
    return ~(x ^ y);
}
fn test5u(x: c_uint) -> c_uint {
    var y: c_uint = IMINU;
    return ~(x + y);
}
fn test6u(x: c_uint) -> c_uint {
    var y: c_uint = IMINU;
    return ~(x - y);
}
fn ctest(a: i32, b: i32) -> void {
    if (test1(a) != b) {
        abort();
    }
    if (test4(a) != b) {
        abort();
    }
}
fn testu(a: c_uint, b: c_uint) -> void {
    if (test1u(a) != b) {
        abort();
    }
    if (test2u(a) != b) {
        abort();
    }
    if (test3u(a) != b) {
        abort();
    }
    if (test4u(a) != b) {
        abort();
    }
    if (test5u(a) != b) {
        abort();
    }
    if (test6u(a) != b) {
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
    var v0: c_uint = 0 as c_uint;
    var v1: c_uint = IMINU;
    var v2: c_uint = (0x12345678 as i32) as c_uint;
    var v3: c_uint = v2 + IMINU;
    var v4: c_uint = (2147483647 as i32) as c_uint;
    var v5: c_uint = (0 - 1) as c_uint;
    testu(v0, v4);
    testu(v1, v5);
    testu(v2, ~(v2 ^ IMINU));
    testu(v3, ~(v3 ^ IMINU));
    testu(v4, v0);
    testu(v5, v1);
    return 0;
}
