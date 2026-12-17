// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/941015-1.c
// tags: portable c89 needs-libc
// c-note: 0xc000000080000000LL and 0xc000000000000001LL exceed the
// c-note: literal range (E313), so they are composed from 16-bit
// c-note: chunks times powers of 65536 in c_ulonglong, then cast to
// c-note: c_longlong for foo1 (the C conversion of the argument).
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn pow65536_2() -> c_ulonglong {
    return (65536 as c_ulonglong) * (65536 as c_ulonglong);
}
fn pow65536_3() -> c_ulonglong {
    return pow65536_2() * (65536 as c_ulonglong);
}
fn big_const_u() -> c_ulonglong {
    return (0xc000 as c_ulonglong) * pow65536_3() + (0x8000 as c_ulonglong) * pow65536_2();
}
fn main_value_u() -> c_ulonglong {
    return (0xc000 as c_ulonglong) * pow65536_3() + (1 as c_ulonglong);
}
fn foo1(value: c_longlong) -> i32 {
    var constant: c_longlong = big_const_u() as c_longlong;
    if (value < constant) {
        return 1;
    }
    return 2;
}
fn foo2(value: c_ulonglong) -> i32 {
    var constant: c_ulonglong = big_const_u();
    if (value < constant) {
        return 1;
    }
    return 2;
}
fn main() -> i32 {
    var value: c_ulonglong = main_value_u();
    var x: i32 = foo1(value as c_longlong);
    var y: i32 = foo2(value);
    if (x != y || x != 1) {
        abort();
    }
    exit(0);
    return 0;
}
