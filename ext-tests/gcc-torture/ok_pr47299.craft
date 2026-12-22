// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr47299.c
// tags: portable c89 needs-libc gcc-ext
// c-note: noinline/noclone attributes are dropped; the product is
// c-note: computed in i32 then cast to c_ushort as the C99 return
// c-note: conversion does.
extern "C" {
    fn abort() -> void;
}
fn foo(x: c_uchar) -> c_ushort {
    return (((x as i32) * 255) as c_ushort);
}
fn main() -> i32 {
    if (foo(0x40 as c_uchar) != (0x3fc0 as c_ushort)) {
        abort();
    }
    return 0;
}
