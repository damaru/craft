// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr89195.c
// tags: portable c89 needs-libc gcc-ext
// c-note: noipa dropped; the 24-bit bit-field i becomes a plain
// c_uint field (the only value stored, 0x123456, fits in 24 bits,
// so no layout is observed); volatile on x is dropped, its read
// c-note: is in unsafe.
extern "C" {
    fn abort() -> void;
}
struct S { i: c_uint }
var x: c_uchar = 0 as c_uchar;
fn foo(d: S) -> i32 {
    var xv: c_uchar = 0 as c_uchar;
    unsafe {
        xv = x;
    }
    return (d.i & (xv as c_uint)) as i32;
}
fn main() -> i32 {
    var d: S = S { i: (0x123456 as u32) as c_uint };
    unsafe {
        x = 0x75 as c_uchar;
    }
    if (foo(d) != (0x56 & 0x75)) {
        abort();
    }
    return 0;
}
