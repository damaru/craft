// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr34971.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the 40-bit unsigned long long bit-field becomes a plain
// c_ulonglong field; assignments mask to 40 bits and the rotate
// c-note: expression (x.b << 8) + (x.b >> 32) is masked to 40 bits
// c-note: (the shift is a multiplication by 256 and the right shift
// c-note: a division by 2^32, both composed from 16-bit chunks).
// c-note: The global struct variable x is accessed inside unsafe.
extern "C" {
    fn abort() -> void;
}
struct foo_s {
    b: c_ulonglong
}
var x: foo_s = foo_s { b: 0 as c_ulonglong };
fn mask40(v: c_ulonglong) -> c_ulonglong {
    var m: c_ulonglong = (1048576 as c_ulonglong) * (1048576 as c_ulonglong) - (1 as c_ulonglong);
    return v & m;
}
fn test1(res: c_ulonglong) -> void {
    var bv: c_ulonglong = 0 as c_ulonglong;
    unsafe {
        bv = x.b;
    }
    var big: c_ulonglong = (65536 as c_ulonglong) * (65536 as c_ulonglong);
    var left: c_ulonglong = mask40(bv * (256 as c_ulonglong));
    var right: c_ulonglong = bv / big;
    var rot: c_ulonglong = mask40(left + right);
    if (rot != mask40(res)) {
        abort();
    }
}
fn main() -> i32 {
    var big: c_ulonglong = (65536 as c_ulonglong) * (65536 as c_ulonglong);
    var v1: c_ulonglong = big + (1 as c_ulonglong);
    unsafe {
        x.b = mask40(v1);
    }
    test1(257 as c_ulonglong);
    var v2: c_ulonglong = big;
    unsafe {
        x.b = mask40(v2);
    }
    test1(1 as c_ulonglong);
    return 0;
}
