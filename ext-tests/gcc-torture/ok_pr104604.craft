// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr104604.c
// tags: portable c99 needs-libc gcc-ext
// c-note: _Complex unsigned is concretized to its real part:
// c-note: both calls pass a plain real value (imaginary part 0),
// c-note: so the complex parameters become the real c_uint and
// c-note: the complex division by that real value is the scalar
// c-note: division below. The noipa attributes are dropped; the
// c-note: global g becomes g_g, read in unsafe.
var g_g: c_uchar = 0 as c_uchar;
extern "C" {
    fn abort() -> void;
}
fn foo_fn(cre: c_uint) -> c_uchar {
    var v: c_uchar = 0 as c_uchar;
    unsafe {
        v = g_g;
    }
    var tre: c_uint = (3 as c_uint) / cre;
    return ((v as c_uint) + tre) as c_uchar;
}
fn bar_fn(cre: c_uint) -> c_uchar {
    var v: c_uchar = 0 as c_uchar;
    unsafe {
        v = g_g;
    }
    var tre: c_uint = (42 as c_uint) / cre;
    return ((v as c_uint) + tre) as c_uchar;
}
fn main() -> i32 {
    var x: c_uchar = foo_fn(7 as c_uint);
    if (x != (0 as c_uchar)) {
        abort();
    }
    if (bar_fn(7 as c_uint) != (6 as c_uchar)) {
        abort();
    }
    return 0;
}
