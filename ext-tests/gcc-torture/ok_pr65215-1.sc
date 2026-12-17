// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr65215-1.c
// tags: portable c99 needs-libc gcc-ext
// c-note: static inline/noinline/noclone dropped; the __CHAR_BIT__
// c-note: and sizeof guards are dropped (8-bit chars, 32-bit
// c-note: unsigned int, 64-bit unsigned long long assumed); large
// c-note: hex constants are composed byte-wise in c_uint/
// c-note: c_ulonglong; __builtin_abort becomes abort.
extern "C" {
    fn abort() -> void;
}
fn foo_fn(x: c_uint) -> c_uint {
    return ((x >> (24 as c_uint))) | (((x >> (8 as c_uint)) & (65280 as c_uint))) | (((x << (8 as c_uint)) & (16711680 as c_uint))) | ((x << (24 as c_uint)));
}
fn bar_fn(x: ptr c_ulonglong) -> c_uint {
    var xp: ptr c_ulonglong = x;
    unsafe {
        return foo_fn((*xp) as c_uint);
    }
    return 0 as c_uint;
}
fn main() -> i32 {
    var dv: c_uint = ((222 as c_uint) << (24 as c_uint)) | ((173 as c_uint) << (16 as c_uint)) | ((190 as c_uint) << (8 as c_uint)) | (239 as c_uint);
    var lv: c_ulonglong = (foo_fn(dv) as c_ulonglong) | (((254 as c_ulonglong) << (56 as c_ulonglong)) | ((237 as c_ulonglong) << (48 as c_ulonglong)) | ((190 as c_ulonglong) << (40 as c_ulonglong)) | ((168 as c_ulonglong) << (32 as c_ulonglong)));
    if (bar_fn((&lv) as ptr c_ulonglong) != dv) {
        abort();
    }
    return 0;
}
