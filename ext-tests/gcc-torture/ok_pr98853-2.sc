// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr98853-2.c
// tags: portable c89 needs-libc gcc-ext
// c-note: noipa is dropped. The __SIZEOF_* conditions resolve to
// c-note: true by hand. Large constants are built from 16-bit chunks
// c-note: (0xfffe0000U is ((0xfffe as c_uint) << 16)).
extern "C" {
    fn abort() -> void;
}
fn foo(x: c_ulonglong, y: c_uint) -> c_ulonglong {
    var m1: c_uint = (0xfffe as c_uint) << 16;
    var r1: c_uint = (x as c_uint) & m1;
    var r2: c_uint = y & (0x1ffff as c_uint);
    return (r1 as c_ulonglong) | (r2 as c_ulonglong);
}
fn main() -> i32 {
    var xv: c_ulonglong = ((0xdead as c_ulonglong) << 48) | ((0xbeef as c_ulonglong) << 32) | ((0xcaf2 as c_ulonglong) << 16) | (0xbabe as c_ulonglong);
    var yv: c_uint = ((0xdeaf as c_uint) << 16) | (0xfeed as c_uint);
    var exp: c_ulonglong = ((0xcaf3 as c_ulonglong) << 16) | (0xfeed as c_ulonglong);
    if (foo(xv, yv) != exp) {
        abort();
    }
    return 0;
}
