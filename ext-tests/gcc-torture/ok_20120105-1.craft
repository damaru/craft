// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20120105-1.c
// tags: portable c99 needs-libc gcc-ext
// c-note: packed attribute dropped (no layout assertion). __builtin_memcpy of the
// c-note: unaligned struct rewritten as a little-endian byte compose of field a;
// c-note: __builtin_memset (zeroing) is the array initializer. sizeof(S)+1 = 13.
// c-note: volatile int i becomes file-scope gi, written in unsafe.
struct S { a: i32, b: i32, c: i32 }
var gi: i32 = 0;
fn extract(p: ptr const c_char) -> i32 {
    var pp: ptr const c_char = p;
    unsafe {
        var v: c_uint = ((pp[0] as c_uchar) as c_uint) + (((pp[1] as c_uchar) as c_uint) << (8 as c_uint)) + (((pp[2] as c_uchar) as c_uint) << (16 as c_uint)) + (((pp[3] as c_uchar) as c_uint) << (24 as c_uint));
        return (v as i32);
    }
}
fn main() -> i32 {
    var p: [13]c_char = [0 as c_char, ..];
    unsafe {
        gi = extract((&p[1]) as ptr const c_char);
    }
    return 0;
}
