// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/shiftdi.c
// tags: portable c89
// c-note: the uint64 typedef is spelled c_ulonglong directly; the
// c_ulonglong mask 0xffffffff and the 0xdeadbeef01234567 argument are
// c-note: composed from 16-bit chunks (literals above i32 max fail
// c-note: E313 even when cast). The *p |= store is in unsafe via a
// c-note: local copy of the ptr parameter (E003).
fn g(x: c_ulonglong, y: i32, z: i32, p: ptr c_ulonglong) -> void {
    var pp: ptr c_ulonglong = p;
    var mask: c_ulonglong = ((0xffff as c_ulonglong) << 16) | (0xffff as c_ulonglong);
    var w: c_ulonglong = (((x >> y) & mask) << ((z & 0x1f) as c_ulonglong));
    unsafe {
        *pp = *pp | ((w & mask) << z);
    }
}
fn main() -> i32 {
    var a: c_ulonglong = 0 as c_ulonglong;
    var arg: c_ulonglong = ((0xdead as c_ulonglong) << 48) | ((0xbeef as c_ulonglong) << 32) | ((0x0123 as c_ulonglong) << 16) | (0x4567 as c_ulonglong);
    g(arg, 0, 0, (&a) as ptr c_ulonglong);
    if (a == (0x01234567 as c_ulonglong)) {
        return 0;
    }
    return 1;
}
