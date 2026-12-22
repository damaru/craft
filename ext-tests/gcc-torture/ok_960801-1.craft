// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/960801-1.c
// tags: portable c89 needs-libc
// c-note: The chained assignment ul = us = l2 = s2 = -1 is sequenced
// c-note: with explicit conversions (each step truncates/widens as
// c-note: in C). The uninitialised locals become 0 before the chain
// c-note: overwrites them. (unsigned short)-1 is 65535, written as a
// c-note: typed literal in each return type.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f() -> c_uint {
    var l2: c_longlong = 0;
    var us: c_ushort = 0;
    var ul: c_ulonglong = 0;
    var s2: c_short = 0;
    s2 = (-1 as c_short);
    l2 = s2 as c_longlong;
    us = l2 as c_ushort;
    ul = us as c_ulonglong;
    return ul as c_uint;
}
fn g() -> c_ulonglong {
    var l2: c_longlong = 0;
    var us: c_ushort = 0;
    var ul: c_ulonglong = 0;
    var s2: c_short = 0;
    s2 = (-1 as c_short);
    l2 = s2 as c_longlong;
    us = l2 as c_ushort;
    ul = us as c_ulonglong;
    return ul;
}
fn main() -> i32 {
    if (f() != (65535 as c_uint)) {
        abort();
    }
    if (g() != (65535 as c_ulonglong)) {
        abort();
    }
    exit(0);
    return 0;
}
