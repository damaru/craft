// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr97386-2.c
// tags: portable c89 needs-libc gcc-ext
// c-note: noipa is dropped. The __CHAR_BIT__/__SIZEOF_* conditions
// c-note: resolve to true by hand, so only the value check remains.
// c-note: 0x800000000000ccccULL is built as ((1 as c_ulonglong) << 63)
// c-note: | 0xcccc and 0x99000199U from 16-bit chunks in c_uint.
extern "C" {
    fn abort() -> void;
}
fn foo(x: i32) -> c_uint {
    var base: c_ulonglong = ((1 as c_ulonglong) << 63) | (0xcccc as c_ulonglong);
    var a: c_ulonglong = (base << x) | (base >> (64 - x));
    var b: c_uint = a as c_uint;
    return (b << 24) | (b >> 8);
}
fn main() -> i32 {
    var exp: c_uint = ((0x9900 as c_uint) << 16) | (0x0199 as c_uint);
    if (foo(1) != exp) {
        abort();
    }
    return 0;
}
