// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr119428.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_memset becomes the 0xff array initializer; the ptr
// c-note: parameter is copied to a local for the pointer advance and the
// c-note: masked byte store in unsafe; noipa dropped.
extern "C" {
    fn abort() -> void;
}
fn foo(x: c_uint, y: ptr c_uchar) -> void {
    var yp: ptr c_uchar = y;
    var sh: c_uint = x >> (3 as c_uint);
    unsafe {
        yp = yp + (sh as usize);
        var cur: c_uchar = *yp;
        var bits: i32 = (1 as i32) << ((x & (7 as c_uint)) as i32);
        var mk: c_uchar = ((0 - bits) as c_uchar);
        *yp = cur & mk;
    }
}
fn main() -> i32 {
    var buf: [8]c_uchar = [255 as c_uchar, ..];
    foo(8 as c_uint, (&buf[0]) as ptr c_uchar);
    if (buf[1] != (254 as c_uchar)) {
        abort();
    }
    return 0;
}
