// source: refs/rust/src/llvm-project/clang/test/C/C99/n835.c
// tags: conformance c99 c89
// review: ok
// c-note: upstream is -verify (c99 ok, c89 warning) for N835: conversion of
// an array expression (not just lvalue) to pointer, exercised by
// c = f().arr[10] where f returns struct S by value (rvalue array member).
// SafeC: struct field that is an array fails E600-slice, array return is
// invalid C shape / does not lower, and ptr derefs do not lower, so S.arr
// is flattened to lane fields a0..a99 is too large: representative lanes
// a0,a10 only plus a0, f() returns S (lane struct) by value, func reads
// f().a10 (the N835 rvalue-array subscript shape becomes rvalue lane read),
// c is i32 standing for char (c_char cast emits undefined helper, avoided).
// Upstream struct has 100 chars; only index 10 is used, noted here. main
// added (upstream none) checks func returns a10 value.
struct S { a0: i32, a10: i32 }
fn f() -> S { return S { a0: 0, a10: 65 }; }
fn func() -> i32 {
    var c: i32 = f().a10;
    return c;
}
fn main() -> i32 {
    if (func() != 65) { return 1; }
    return 0;
}
