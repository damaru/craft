// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr65215-3.c
// tags: portable c99 needs-libc gcc-ext
// c-note: struct S bit-fields l1:24/l2:8/l3:32 become plain
// c-note: c_ulonglong fields (all stored values fit their C widths,
// c-note: only the semantic field reads matter; struct renamed
// c-note: S_s); static inline/noinline/noclone dropped; the
// c-note: __CHAR_BIT__/sizeof guards are dropped; large hex
// c-note: constants are composed byte-wise; abort from extern.
extern "C" {
    fn abort() -> void;
}
struct S_s { l1: c_ulonglong, l2: c_ulonglong, l3: c_ulonglong }
fn foo_fn(x: c_uint) -> c_uint {
    return ((x >> (24 as c_uint))) | (((x >> (8 as c_uint)) & (65280 as c_uint))) | (((x << (8 as c_uint)) & (16711680 as c_uint))) | ((x << (24 as c_uint)));
}
fn bar_fn(x: ptr S_s) -> c_ulonglong {
    var xp: ptr S_s = x;
    var a1: c_ulonglong = 0 as c_ulonglong;
    var a2: c_ulonglong = 0 as c_ulonglong;
    var a3: c_ulonglong = 0 as c_ulonglong;
    unsafe {
        a1 = (*xp).l1;
        a2 = (*xp).l2;
        a3 = (*xp).l3;
    }
    var x1: c_ulonglong = (foo_fn((((a1 as c_uint) << (8 as c_uint)) | (a2 as c_uint)))) as c_ulonglong;
    var x2: c_ulonglong = (foo_fn(a3 as c_uint)) as c_ulonglong;
    return ((x2 << (32 as c_ulonglong)) | x1);
}
fn main() -> i32 {
    var s: S_s = S_s { l1: ((222 as c_ulonglong) << (16 as c_ulonglong)) | ((173 as c_ulonglong) << (8 as c_ulonglong)) | (190 as c_ulonglong), l2: 239 as c_ulonglong, l3: ((254 as c_ulonglong) << (24 as c_ulonglong)) | ((237 as c_ulonglong) << (16 as c_ulonglong)) | ((190 as c_ulonglong) << (8 as c_ulonglong)) | (168 as c_ulonglong) };
    var lv: c_ulonglong = bar_fn((&s) as ptr S_s);
    if (foo_fn((lv >> (32 as c_ulonglong)) as c_uint) != (s.l3 as c_uint)) {
        abort();
    }
    if (((foo_fn(lv as c_uint)) >> (8 as c_uint)) != (s.l1 as c_uint)) {
        abort();
    }
    if (((foo_fn(lv as c_uint)) & (255 as c_uint)) != (s.l2 as c_uint)) {
        abort();
    }
    return 0;
}
