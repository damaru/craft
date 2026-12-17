// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20040409-2.c
// tags: portable c89 needs-libc needs-cpp
// c-note: INT_MIN is const IMIN and (unsigned)INT_MIN is IMINU; large
// c-note: hex literals are built from IMIN/-1/small constants (E313);
// c-note: test is renamed ctest (reserved identifier); 16-bit block
// c-note: dropped as dead on this target.
extern "C" {
    fn abort() -> void;
}
const IMIN: i32 = -2147483647 - 1;
const IMINU: c_uint = IMIN as c_uint;
const K: c_uint = 4660 as c_uint;
fn test1(x: i32) -> i32 {
    return (x ^ IMIN) ^ 4660;
}
fn test1u(x: c_uint) -> c_uint {
    return (x ^ IMINU) ^ K;
}
fn test2(x: i32) -> i32 {
    return (x ^ 4660) ^ IMIN;
}
fn test2u(x: c_uint) -> c_uint {
    return (x ^ K) ^ IMINU;
}
fn test3u(x: c_uint) -> c_uint {
    return (x + IMINU) ^ K;
}
fn test4u(x: c_uint) -> c_uint {
    return (x ^ K) + IMINU;
}
fn test5u(x: c_uint) -> c_uint {
    return (x - IMINU) ^ K;
}
fn test6u(x: c_uint) -> c_uint {
    return (x ^ K) - IMINU;
}
fn test7(x: i32) -> i32 {
    var y: i32 = IMIN;
    var z: i32 = 4660;
    return (x ^ y) ^ z;
}
fn test7u(x: c_uint) -> c_uint {
    var y: c_uint = IMINU;
    var z: c_uint = K;
    return (x ^ y) ^ z;
}
fn test8(x: i32) -> i32 {
    var y: i32 = 4660;
    var z: i32 = IMIN;
    return (x ^ y) ^ z;
}
fn test8u(x: c_uint) -> c_uint {
    var y: c_uint = K;
    var z: c_uint = IMINU;
    return (x ^ y) ^ z;
}
fn test9u(x: c_uint) -> c_uint {
    var y: c_uint = IMINU;
    var z: c_uint = K;
    return (x + y) ^ z;
}
fn test10u(x: c_uint) -> c_uint {
    var y: c_uint = K;
    var z: c_uint = IMINU;
    return (x ^ y) + z;
}
fn test11u(x: c_uint) -> c_uint {
    var y: c_uint = IMINU;
    var z: c_uint = K;
    return (x - y) ^ z;
}
fn test12u(x: c_uint) -> c_uint {
    var y: c_uint = K;
    var z: c_uint = IMINU;
    return (x ^ y) - z;
}
fn ctest(a: i32, b: i32) -> void {
    if (test1(a) != b) {
        abort();
    }
    if (test2(a) != b) {
        abort();
    }
    if (test7(a) != b) {
        abort();
    }
    if (test8(a) != b) {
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
    if (test7u(a) != b) {
        abort();
    }
    if (test8u(a) != b) {
        abort();
    }
    if (test9u(a) != b) {
        abort();
    }
    if (test10u(a) != b) {
        abort();
    }
    if (test11u(a) != b) {
        abort();
    }
    if (test12u(a) != b) {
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
    var v0: c_uint = 0 as c_uint;
    var vk: c_uint = K;
    var v1: c_uint = IMINU;
    var v2: c_uint = IMINU + K;
    var v3: c_uint = (2147483647 as i32) as c_uint;
    var v4: c_uint = (0 - 1) as c_uint;
    var v5: c_uint = v4 - K;
    var v6: c_uint = v3 - K;
    testu(v0, v2);
    testu(vk, v1);
    testu(v1, vk);
    testu(v2, v0);
    testu(v3, v5);
    testu(v4, v6);
    return 0;
}
