// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr37924.c
// tags: portable c89 needs-libc
// c-note: the globals a (signed char) and b (unsigned char) are var
// c-note: globals read and written inside unsafe. The right shift
// c-note: by 9 is a division by 512 in c_uint. Assignments of the
// c-note: bit patterns 0x80 and 0xff to signed char a spell the
// c-note: signed values -128 and -1. In the two a < 0 checks the C
// c-note: expression test1() != (a < 0) ? 0 : (-1U >> 9) parses as
// c-note: ((test1() != (a < 0)) ? 0 : (-1U >> 9)) because != binds
// c-note: tighter than ?:; that grouping is sequenced into t1, alt
// c-note: and expr locals, with alt mirroring a < 0.
extern "C" {
    fn abort() -> void;
}
var a: c_schar = 0 as c_schar;
var b: c_uchar = 0 as c_uchar;
fn test1() -> c_uint {
    var c: i32 = -1;
    var av: i32 = 0;
    unsafe {
        av = a as i32;
    }
    var xv: i32 = av ^ c;
    return (xv as c_uint) / (512 as c_uint);
}
fn test2() -> c_uint {
    var c: i32 = -1;
    var bv: i32 = 0;
    unsafe {
        bv = b as i32;
    }
    var xv: i32 = bv ^ c;
    return (xv as c_uint) / (512 as c_uint);
}
fn main() -> i32 {
    var neg1u: c_uint = (0 as c_uint) - (1 as c_uint);
    var big: c_uint = neg1u / (512 as c_uint);
    unsafe {
        a = 0 as c_schar;
    }
    if (test1() != big) {
        abort();
    }
    unsafe {
        a = 64 as c_schar;
    }
    if (test1() != big) {
        abort();
    }
    {
        unsafe {
            a = (-128) as c_schar;
        }
        var al: i32 = -128;
        var t1: c_uint = test1();
        var alt: c_uint = if (al < 0) { 1 as c_uint } else { 0 as c_uint };
        var expr: c_uint = if (t1 != alt) { 0 as c_uint } else { big };
        if (expr != (0 as c_uint)) {
            abort();
        }
    }
    {
        unsafe {
            a = (-1) as c_schar;
        }
        var al: i32 = -1;
        var t1: c_uint = test1();
        var alt: c_uint = if (al < 0) { 1 as c_uint } else { 0 as c_uint };
        var expr: c_uint = if (t1 != alt) { 0 as c_uint } else { big };
        if (expr != (0 as c_uint)) {
            abort();
        }
    }
    unsafe {
        b = 0 as c_uchar;
    }
    if (test2() != big) {
        abort();
    }
    unsafe {
        b = 64 as c_uchar;
    }
    if (test2() != big) {
        abort();
    }
    unsafe {
        b = 128 as c_uchar;
    }
    if (test2() != big) {
        abort();
    }
    unsafe {
        b = 255 as c_uchar;
    }
    if (test2() != big) {
        abort();
    }
    return 0;
}
