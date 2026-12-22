// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr32244-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the 40-bit unsigned long long bit-field becomes a plain
// c_ulonglong field; assignments and the shifted read go through
// c-note: mask40 because the C shift is carried out in 40-bit
// c-note: precision. The global struct variable x is accessed in
// c-note: unsafe.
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
    var mult: c_ulonglong = (65536 as c_ulonglong) * (65536 as c_ulonglong);
    var shifted: c_ulonglong = mask40(bv * mult);
    if (shifted != res) {
        abort();
    }
}
fn main() -> i32 {
    unsafe {
        x.b = mask40(256 as c_ulonglong);
    }
    test1(0 as c_ulonglong);
    return 0;
}
