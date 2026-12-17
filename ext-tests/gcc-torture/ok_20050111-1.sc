// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20050111-1.c
// tags: portable c89 needs-libc
// c-note: sizeof(long long) becomes sizeof(c_longlong); the ULL
// c-note: literals 0xffffffff and 0x25ff00ff00 are built from 16-bit
// c-note: chunks, as literals above i32 range are rejected.
extern "C" {
    fn abort() -> void;
}
fn foo(x: c_ulonglong) -> c_uint {
    var u: c_uint = 0;
    if (x == (0 as c_ulonglong)) {
        return 0;
    }
    u = (x >> 32) as c_uint;
    return u;
}
fn bar(x: c_ushort) -> c_ulonglong {
    return (x as c_ulonglong) << 32;
}
fn main() -> i32 {
    var lo32: c_ulonglong = ((65535 as c_ulonglong) << 16) | (65535 as c_ulonglong);
    var big1: c_ulonglong = ((0x25ff as c_ulonglong) << 24) | ((0xff as c_ulonglong) << 8);
    if (sizeof(c_longlong) != 8) {
        return 0;
    }
    if (foo(0 as c_ulonglong) != 0) {
        abort();
    }
    if (foo(lo32) != 0) {
        abort();
    }
    if (foo(big1) != (0x25 as c_uint)) {
        abort();
    }
    if (bar(0 as c_ushort) != (0 as c_ulonglong)) {
        abort();
    }
    if (bar(0x25 as c_ushort) != ((0x25 as c_ulonglong) << 32)) {
        abort();
    }
    return 0;
}
