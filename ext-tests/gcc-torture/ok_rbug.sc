// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ieee/rbug.c
// tags: portable c89 needs-libc
// c-note: the __i386__/FreeBSD fpsetprec block is dropped (not this
// c-note: target); sizeof(double) >= 8 is kept as sizeof(f64), true on
// c-note: this target. Large ULL literals are composed from 16-bit
// c-note: chunks (a literal above i32 max fails E313 even when cast).
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn d(k: c_ulonglong) -> f64 {
    var x: f64 = k as f64;
    return x;
}
fn s(k: c_ulonglong) -> f32 {
    var x: f32 = k as f32;
    return x;
}
fn main() -> i32 {
    var k: c_ulonglong = 0 as c_ulonglong;
    var x: f64 = 0.0;
    if (sizeof(f64) >= (8 as usize)) {
        k = ((0x8693 as c_ulonglong) << 48) | ((0xba6d as c_ulonglong) << 32) | ((0x7d22 as c_ulonglong) << 16) | (0x0401 as c_ulonglong);
        x = d(k);
        k = x as c_ulonglong;
        if (k != (((0x8693 as c_ulonglong) << 48) | ((0xba6d as c_ulonglong) << 32) | ((0x7d22 as c_ulonglong) << 16) | (0x0800 as c_ulonglong))) {
            abort();
        }
    }
    k = ((0x8234 as c_ulonglong) << 48) | ((0x5080 as c_ulonglong) << 32) | (0x0001 as c_ulonglong);
    x = s(k) as f64;
    k = x as c_ulonglong;
    if (k != (((0x8234 as c_ulonglong) << 48) | ((0x5100 as c_ulonglong) << 32))) {
        abort();
    }
    exit(0 as c_int);
    return 0;
}
