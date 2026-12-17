// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr20187-1.c
// tags: portable c89 needs-libc
// c-note: the function named test is renamed test_fn (test is a reserved
// c-note: prelude name). The (a ? a : 1) is spelled as an if expression,
// c-note: the casts go through c_ulonglong then c_uchar explicitly, and
// c-note: file-scope vars a/b are read inside unsafe.
var a: i32 = 257;
var b: i32 = 256;
fn test_fn() -> i32 {
    var av: i32 = 0;
    var bv: i32 = 0;
    unsafe {
        av = a;
        bv = b;
    }
    var t: i32 = 0;
    if (av != 0) { t = av; } else { t = 1; }
    var prod: i32 = t * bv;
    var aand: i32 = t & prod;
    var ull: c_ulonglong = aand as c_ulonglong;
    var uc: c_uchar = ull as c_uchar;
    if (uc != 0) { return 0; }
    return 1;
}
fn main() -> i32 {
    return 1 - test_fn();
}
