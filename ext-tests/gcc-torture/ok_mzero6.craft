// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ieee/mzero6.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_copysign(1.0, v) != -1.0 is rewritten by inspecting
// c-note: the sign bit of v through a union (the 2^63 mask is built from
// c-note: a u64 local and cast, since large literals are rejected).
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
union Du { d: f64, u: c_ulonglong }
fn func(d: f64, n: i32) -> f64 {
    if (n == 0) {
        return d;
    } else {
        return d + func(d, n - 1);
    }
}
fn main() -> i32 {
    var mz: f64 = 0.0 / (0.0 - 5.0);
    var res: f64 = func(mz, 10);
    var u: Du = Du { d: 0.0 };
    var bits: c_ulonglong = 0 as c_ulonglong;
    unsafe {
        u.d = res;
        bits = u.u;
    }
    var top: u64 = 0x8000000000000000;
    var mask: c_ulonglong = top as c_ulonglong;
    if ((bits & mask) == (0 as c_ulonglong)) {
        abort();
    }
    exit(0);
    return 0;
}
