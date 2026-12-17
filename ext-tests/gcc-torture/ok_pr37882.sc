// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr37882.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the 3-bit unsigned char bit-field becomes a plain
// c_uchar field; the assignment masks with 7 as the C bit-field
// c-note: conversion does (4 truncates to 0). The global struct is
// c-note: renamed sdata and accessed inside unsafe;
// c-note: __builtin_abort becomes abort.
extern "C" {
    fn abort() -> void;
}
struct S_s {
    b: c_uchar
}
var sdata: S_s = S_s { b: 0 as c_uchar };
fn main() -> i32 {
    unsafe {
        sdata.b = (4 as c_uchar) & (7 as c_uchar);
    }
    var bv: c_uchar = 0 as c_uchar;
    unsafe {
        bv = sdata.b;
    }
    if (bv > (0 as c_uchar) && bv < (4 as c_uchar)) {
        abort();
    }
    return 0;
}
