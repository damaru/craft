// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/950512-1.c
// tags: portable c89 needs-libc
// c-note: (x != 0) becomes ((x != 0) as i32) cast to the unsigned
// c-note: type. ~(unsigned)0 is written ~(0 as c_uint), likewise for
// c-note: c_ulonglong.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f1(x: i32) -> c_uint {
    var b: c_uint = ((x != 0) as i32) as c_uint;
    return (b - (3 as c_uint)) / (2 as c_uint);
}
fn f2(x: i32) -> c_ulonglong {
    var b: c_ulonglong = ((x != 0) as i32) as c_ulonglong;
    return (b - (3 as c_ulonglong)) / (2 as c_ulonglong);
}
fn main() -> i32 {
    if (f1(1) != ((~(0 as c_uint)) >> (1 as c_uint))) {
        abort();
    }
    if (f1(0) != (((~(0 as c_uint)) >> (1 as c_uint)) - (1 as c_uint))) {
        abort();
    }
    if (f2(1) != ((~(0 as c_ulonglong)) >> (1 as c_ulonglong))) {
        abort();
    }
    if (f2(0) != (((~(0 as c_ulonglong)) >> (1 as c_ulonglong)) - (1 as c_ulonglong))) {
        abort();
    }
    exit(0);
    return 0;
}
