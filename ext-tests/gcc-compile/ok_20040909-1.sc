// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20040909-1.c
// tags: portable c89 gcc-ext
// c-note: static __inline__ dropped (plain fns). The empty implicit-
// c-note: int one_utf8_to_utf16 body given -> i32 with return 0;
// c-note: conversion_loop's unsigned char result is the int result
// c-note: narrowed with as.
type conv_fn = () -> i32;
fn one_utf8_to_utf16() -> i32 {
    return 0;
}
fn conversion_loop(one_conversion: conv_fn) -> c_uchar {
    var r: i32 = one_conversion();
    return r as c_uchar;
}
fn convert_utf8_utf16() -> c_uchar {
    return conversion_loop(one_utf8_to_utf16);
}
