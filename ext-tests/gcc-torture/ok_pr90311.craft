// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr90311.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_add_overflow((unsigned char) a, b, &c) is
// c-note: rewritten as an i64 sum truncated to c_uint c (its
// c-note: overflow result is unused in C); global a/b accesses are
// c-note: copied in/out inside unsafe.
extern "C" {
    fn abort() -> void;
}
var ga: i32 = 0;
var gb: i32 = 0;
fn main() -> i32 {
    var av: i32 = 0;
    var bv: i32 = 0;
    unsafe {
        av = ga;
        bv = gb;
    }
    var sum: i64 = ((av as c_uchar) as i64) + (bv as i64);
    var cv: c_uint = sum as c_uint;
    var lt: i32 = (cv < ((av as c_uchar) as c_uint)) as i32;
    unsafe {
        gb = bv - lt;
    }
    var xv: c_ulonglong = 0 as c_ulonglong;
    unsafe {
        xv = gb as c_ulonglong;
    }
    if (xv != (0 as c_ulonglong)) {
        abort();
    }
    return 0;
}
