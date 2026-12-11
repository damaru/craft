// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/ext-10.c
// tags: portable needs-cpp needs-libc c23
// c-note: dg-do compile -std=gnu23 -Wformat; the test checks the
// c-note: deprecated %qb/%Lb length modifiers with the C23 %b
// c-note: conversion. SafeC has no format checking, so the forms
// c-note: type-check as written. #include "format.h" resolved by
// c-note: hand: u_quad_t (ullong) becomes c_ulonglong, so uqp is
// c-note: ptr c_ulonglong. main added (compile-only C file).
extern "C" {
    fn scanf(fmt: ptr const c_char, ...) -> c_int;
}
fn foo(uqp: ptr c_ulonglong, ullp: ptr c_ulonglong) -> void {
    var r0: c_int = scanf("%qb", uqp);
    var r1: c_int = scanf("%Lb", ullp);
    return;
}
fn main() -> i32 {
    return 0;
}
