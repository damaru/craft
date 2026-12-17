// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr65215-5.c
// tags: portable c99 needs-libc gcc-ext
// c-note: struct S is renamed S_s; noinline/noclone and the
// c-note: __CHAR_BIT__/sizeof guards are dropped; p[i] reads go
// c-note: through local pointer copies in unsafe; large hex
// c-note: constants (0x03040506/0x06050403) are composed
// c-note: byte-wise in c_uint; __builtin_abort becomes abort.
extern "C" {
    fn abort() -> void;
}
struct S_s { a: c_uint, b: [5]c_uchar }
fn foo_fn(p: ptr c_uchar) -> c_uint {
    var pp: ptr c_uchar = p;
    unsafe {
        return (((pp[0] as c_uint) << (24 as c_uint)) | ((pp[1] as c_uint) << (16 as c_uint)) | ((pp[2] as c_uint) << (8 as c_uint)) | (pp[3] as c_uint));
    }
    return 0 as c_uint;
}
fn bar_fn(p: ptr c_uchar) -> c_uint {
    var pp: ptr c_uchar = p;
    unsafe {
        return (((pp[3] as c_uint) << (24 as c_uint)) | ((pp[2] as c_uint) << (16 as c_uint)) | ((pp[1] as c_uint) << (8 as c_uint)) | (pp[0] as c_uint));
    }
    return 0 as c_uint;
}
fn main() -> i32 {
    var s: S_s = S_s { a: 1 as c_uint, b: [2 as c_uchar, 3 as c_uchar, 4 as c_uchar, 5 as c_uchar, 6 as c_uchar] };
    var bp: ptr c_uchar = null;
    unsafe {
        bp = (&s.b[1]) as ptr c_uchar;
    }
    var exp1: c_uint = ((3 as c_uint) << (24 as c_uint)) | ((4 as c_uint) << (16 as c_uint)) | ((5 as c_uint) << (8 as c_uint)) | (6 as c_uint);
    var exp2: c_uint = ((6 as c_uint) << (24 as c_uint)) | ((5 as c_uint) << (16 as c_uint)) | ((4 as c_uint) << (8 as c_uint)) | (3 as c_uint);
    if (foo_fn(bp) != exp1 || bar_fn(bp) != exp2) {
        abort();
    }
    return 0;
}
