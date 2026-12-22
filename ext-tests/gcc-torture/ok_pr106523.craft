// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr106523.c
// tags: portable c99 needs-libc gcc-ext
// c-note: the noipa attribute is dropped; the __CHAR_BIT__ /
// c-note: __SIZEOF_INT__ guard is dropped (8 and 4 on this
// c-note: target); volatile on x/y is dropped; __builtin_abort
// c-note: becomes abort. -y is spelled (0 - y) in c_uint.
extern "C" {
    fn abort() -> void;
}
fn f7(x: c_uchar, y: c_uint) -> c_uchar {
    var t: c_uint = x as c_uint;
    var r: c_uint = (t << y) | (t >> (((0 as c_uint) - y) & (7 as c_uint)));
    return r as c_uchar;
}
fn main() -> i32 {
    var x: c_uchar = 152 as c_uchar;
    var y: c_uint = 19 as c_uint;
    if (f7(x, y) != (4 as c_uchar)) {
        abort();
    }
    return 0;
}
