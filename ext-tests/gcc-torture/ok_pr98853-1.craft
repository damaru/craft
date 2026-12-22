// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr98853-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: noipa is dropped. The __SIZEOF_*/__BYTE_ORDER__ conditions
// c-note: resolve to the little-endian branch by hand, and the
// c-note: __builtin_memcpy of bytes 2..3 of y into x is rewritten as
// c-note: explicit shifts/masks: x keeps its low 16 bits and takes
// c-note: bits 16..31 of y. Large constants are built from 16-bit
// c-note: chunks.
extern "C" {
    fn abort() -> void;
}
fn foo(x: c_uint, y: c_ulonglong, z: c_ulonglong) -> c_ulonglong {
    var low: c_uint = x & (0xffff as c_uint);
    var mid: c_uint = ((y >> 16) as c_uint) & ((0xffff as c_uint) << 16);
    var xn: c_uint = low | mid;
    return (xn as c_ulonglong) + z;
}
fn main() -> i32 {
    var xv: c_uint = ((0x4444 as c_uint) << 16) | (0x4444 as c_uint);
    var yv: c_ulonglong = ((0x1111 as c_ulonglong) << 48) | ((0x1111 as c_ulonglong) << 32) | ((0x1111 as c_ulonglong) << 16) | (0x1111 as c_ulonglong);
    var zv: c_ulonglong = ((0x2222 as c_ulonglong) << 48) | ((0x2222 as c_ulonglong) << 32) | ((0x2222 as c_ulonglong) << 16) | (0x2222 as c_ulonglong);
    var exp: c_ulonglong = ((0x2222 as c_ulonglong) << 48) | ((0x2222 as c_ulonglong) << 32) | ((0x3333 as c_ulonglong) << 16) | (0x6666 as c_ulonglong);
    if (foo(xv, yv, zv) != exp) {
        abort();
    }
    return 0;
}
