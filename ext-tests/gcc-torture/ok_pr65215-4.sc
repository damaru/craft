// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr65215-4.c
// tags: portable c99 needs-libc gcc-ext
// c-note: struct S bit-field l1:48 becomes a plain c_ulonglong
// c-note: field (the stored value fits in 48 bits; struct renamed
// c-note: S_s); static inline/noinline/noclone dropped; the
// c-note: __CHAR_BIT__/sizeof guards are dropped; large hex
// c-note: constants are composed byte-wise; abort from extern.
extern "C" {
    fn abort() -> void;
}
struct S_s { l1: c_ulonglong }
fn foo_fn(x: c_uint) -> c_uint {
    return ((x >> (24 as c_uint))) | (((x >> (8 as c_uint)) & (65280 as c_uint))) | (((x << (8 as c_uint)) & (16711680 as c_uint))) | ((x << (24 as c_uint)));
}
fn bar_fn(x: ptr S_s) -> c_uint {
    var xp: ptr S_s = x;
    unsafe {
        return foo_fn(((*xp).l1) as c_uint);
    }
    return 0 as c_uint;
}
fn main() -> i32 {
    var dv: c_uint = ((222 as c_uint) << (24 as c_uint)) | ((173 as c_uint) << (16 as c_uint)) | ((190 as c_uint) << (8 as c_uint)) | (239 as c_uint);
    var s: S_s = S_s { l1: 0 as c_ulonglong };
    s.l1 = (foo_fn(dv) as c_ulonglong) | (((65261 as c_ulonglong)) << (32 as c_ulonglong));
    if (bar_fn((&s) as ptr S_s) != dv) {
        abort();
    }
    return 0;
}
