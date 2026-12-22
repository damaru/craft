// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr97386-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: noipa is dropped. __builtin_bswap16 is rewritten as explicit
// c-note: byte swapping of the low 16 bits. The __CHAR_BIT__==8 and
// c-note: __SIZEOF_SHORT__==2 conditions resolve to true by hand, so
// c-note: only the x != 0xcc check remains.
extern "C" {
    fn abort() -> void;
}
fn foo(c: c_uint) -> c_uchar {
    var sh: i32 = c as i32;
    var negc: c_uint = (0 as c_uint) - c;
    var sh2: i32 = (negc & (63 as c_uint)) as i32;
    var v: c_ulonglong = ((0xcccc as c_ulonglong) << sh) | ((0xcccc as c_ulonglong) >> sh2);
    var lo: c_ulonglong = v & (0xffff as c_ulonglong);
    var swapped: c_ulonglong = ((lo & (0xff as c_ulonglong)) << 8) | ((lo >> 8) & (0xff as c_ulonglong));
    return swapped as c_uchar;
}
fn main() -> i32 {
    var x: c_uchar = foo(0 as c_uint);
    if (x != (0xcc as c_uchar)) {
        abort();
    }
    return 0;
}
