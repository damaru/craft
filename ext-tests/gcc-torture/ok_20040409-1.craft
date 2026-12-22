// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20040409-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: #include <limits.h> resolved for 32-bit int: INT_MIN is the
// c-note: const IMIN (-2147483647-1); hex literals above i32 max are
// c-note: built from IMIN / -1 / small literals via casts, since large
// c-note: literals in c_uint context fail E313. test is renamed ctest
// c-note: (test is a reserved identifier). The INT_MAX==32767 block is
// c-note: dead here and dropped.
extern "C" {
    fn abort() -> void;
}
const IMIN: i32 = -2147483647 - 1;
const IMINU: c_uint = IMIN as c_uint;
fn test1(x: i32) -> i32 {
    return x ^ IMIN;
}
fn test1u(x: c_uint) -> c_uint {
    return x ^ IMINU;
}
fn test2u(x: c_uint) -> c_uint {
    return x + IMINU;
}
fn test3u(x: c_uint) -> c_uint {
    return x - IMINU;
}
fn test4(x: i32) -> i32 {
    var y: i32 = IMIN;
    return x ^ y;
}
fn test4u(x: c_uint) -> c_uint {
    var y: c_uint = IMINU;
    return x ^ y;
}
fn test5u(x: c_uint) -> c_uint {
    var y: c_uint = IMINU;
    return x + y;
}
fn test6u(x: c_uint) -> c_uint {
    var y: c_uint = IMINU;
    return x - y;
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
    ctest(0, IMIN);
    ctest(IMIN, 0);
    ctest(0x12345678, IMIN + 0x12345678);
    ctest(IMIN + 0x12345678, 0x12345678);
    ctest(2147483647, 0 - 1);
    ctest(0 - 1, 2147483647);
    var v0: c_uint = 0 as c_uint;
    var v1: c_uint = IMINU;
    var v2: c_uint = (0x12345678 as i32) as c_uint;
    var v3: c_uint = v2 + IMINU;
    var v4: c_uint = (2147483647 as i32) as c_uint;
    var v5: c_uint = (0 - 1) as c_uint;
    testu(v0, v1);
    testu(v1, v0);
    testu(v2, v3);
    testu(v3, v2);
    testu(v4, v5);
    testu(v5, v4);
    return 0;
}
