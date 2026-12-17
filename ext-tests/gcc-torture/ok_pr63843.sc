// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr63843.c
// tags: portable c99 needs-libc gcc-ext
// c-note: __builtin_memcpy into/out of unsigned int/short locals is
// c-note: concretised as little-endian byte compose/write-back
// c-note: through a local pointer copy in unsafe (the target byte
// c-note: order the C code assumes); __CHAR_BIT__/sizeof guards and
// c-note: attributes are dropped; __builtin_abort becomes abort.
extern "C" {
    fn abort() -> void;
}
fn foo_fn(v: c_ushort) -> c_ushort {
    return ((((v as c_uint) << (8 as c_uint)) | ((v as c_uint) >> (8 as c_uint))) as c_ushort);
}
fn bar_fn(x: ptr c_uchar) -> c_ushort {
    var xp: ptr c_uchar = x;
    var a: c_uint = 0 as c_uint;
    var b: c_ushort = 0;
    unsafe {
        a = (xp[0] as c_uint) | ((xp[1] as c_uint) << (8 as c_uint)) | ((xp[2] as c_uint) << (16 as c_uint)) | ((xp[3] as c_uint) << (24 as c_uint));
        a = a ^ (((128 as c_uint) << (24 as c_uint)) | ((128 as c_uint) << (16 as c_uint)) | ((128 as c_uint) << (8 as c_uint)) | (128 as c_uint));
        xp[0] = a as c_uchar;
        xp[1] = ((a >> (8 as c_uint)) as c_uchar);
        xp[2] = ((a >> (16 as c_uint)) as c_uchar);
        xp[3] = ((a >> (24 as c_uint)) as c_uchar);
        var bv: c_uint = (xp[2] as c_uint) | ((xp[3] as c_uint) << (8 as c_uint));
        b = bv as c_ushort;
    }
    return foo_fn(b);
}
fn main() -> i32 {
    var xarr: [8]c_uchar = [1 as c_uchar, 1 as c_uchar, 1 as c_uchar, 1 as c_uchar, 0 as c_uchar, 0 as c_uchar, 0 as c_uchar, 0 as c_uchar];
    var expv: c_ushort = (32641 as i32) as c_ushort;
    if (bar_fn((&xarr[0]) as ptr c_uchar) != expv) {
        abort();
    }
    return 0;
}
