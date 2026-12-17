// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr108789.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_add_overflow/__builtin_mul_overflow are
// c-note: rewritten in c_ulonglong arithmetic (both operands are
// c-note: c_uint, so sum/product fit), writing the wrapped
// c-note: result through r and returning the overflow flag.
// c-note: __INT_MAX__ + 1U is built from a u32 local const (the
// c-note: literal exceeds the c_uint literal range); the
// c-note: sizeof(int) * __CHAR_BIT__ shifts are the concrete
// c-note: 8 and 16.
extern "C" {
    fn abort() -> void;
}
fn add_fn(r: ptr c_uint, a: ptr const c_uint, b: ptr const c_uint) -> i32 {
    const max_u: u64 = 4294967295;
    var av: c_uint = 0 as c_uint;
    var bv: c_uint = 0 as c_uint;
    unsafe {
        av = *a;
        bv = *b;
    }
    var s: c_ulonglong = (av as c_ulonglong) + (bv as c_ulonglong);
    var rp: ptr c_uint = r;
    unsafe {
        *rp = s as c_uint;
    }
    if (s > (max_u as c_ulonglong)) {
        return 1;
    }
    return 0;
}
fn mul_fn(r: ptr c_uint, a: ptr const c_uint, b: ptr const c_uint) -> i32 {
    const max_u: u64 = 4294967295;
    var av: c_uint = 0 as c_uint;
    var bv: c_uint = 0 as c_uint;
    unsafe {
        av = *a;
        bv = *b;
    }
    var p: c_ulonglong = (av as c_ulonglong) * (bv as c_ulonglong);
    var rp: ptr c_uint = r;
    unsafe {
        *rp = p as c_uint;
    }
    if (p > (max_u as c_ulonglong)) {
        return 1;
    }
    return 0;
}
fn main() -> i32 {
    var x: c_uint = 0 as c_uint;
    const imax_u: u32 = 2147483647;
    x = ((imax_u as c_uint) + (1 as c_uint)) / (2 as c_uint);
    if (add_fn((&x) as ptr c_uint, (&x) as ptr const c_uint, (&x) as ptr const c_uint) != 0) {
        abort();
    }
    x = (1 as c_uint) << 8;
    if (mul_fn((&x) as ptr c_uint, (&x) as ptr const c_uint, (&x) as ptr const c_uint) != 0) {
        abort();
    }
    x = (imax_u as c_uint) + (1 as c_uint);
    if (add_fn((&x) as ptr c_uint, (&x) as ptr const c_uint, (&x) as ptr const c_uint) == 0) {
        abort();
    }
    x = (1 as c_uint) << 16;
    if (mul_fn((&x) as ptr c_uint, (&x) as ptr const c_uint, (&x) as ptr const c_uint) == 0) {
        abort();
    }
    return 0;
}
