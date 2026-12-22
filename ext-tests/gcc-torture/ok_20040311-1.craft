// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20040311-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: INT_BITS (sizeof(int)*8) is resolved to the literal 32 for
// c-note: this target; (unsigned)-1 is built as (0-1) cast to c_uint.
extern "C" {
    fn abort() -> void;
}
fn test1(x: i32) -> i32 {
    return -(x >> 31);
}
fn test2(x: c_uint) -> i32 {
    return -(((x >> 31) as i32));
}
fn test3(x: i32) -> i32 {
    var y: i32 = 31;
    return -(x >> y);
}
fn test4(x: c_uint) -> i32 {
    var y: i32 = 31;
    return -(((x >> y) as i32));
}
fn main() -> i32 {
    if (test1(0) != 0) {
        abort();
    }
    if (test1(1) != 0) {
        abort();
    }
    if (test1(0 - 1) != 1) {
        abort();
    }
    if (test2(0 as c_uint) != 0) {
        abort();
    }
    if (test2(1 as c_uint) != 0) {
        abort();
    }
    if (test2((0 - 1) as c_uint) != 0 - 1) {
        abort();
    }
    if (test3(0) != 0) {
        abort();
    }
    if (test3(1) != 0) {
        abort();
    }
    if (test3(0 - 1) != 1) {
        abort();
    }
    if (test4(0 as c_uint) != 0) {
        abort();
    }
    if (test4(1 as c_uint) != 0) {
        abort();
    }
    if (test4((0 - 1) as c_uint) != 0 - 1) {
        abort();
    }
    return 0;
}
