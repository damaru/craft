// source: refs/rust/src/llvm-project/clang/test/C/C23/n3035.c
// tags: c23
// review: fixed val.hi is -1 (bits 32..63 of 2^65-1), not 1023
// c-note: upstream is -verify for _BitInt fixes (N3035): a 66-bit bit-precise literal 0x1FFFF...wb used as initializer for _BitInt(66) Val (well formed) and for intmax_t WrongVal (expected-warning: conversion changes value to -1), an expected-error for the same literal in a preprocessor #if (too large for any integer type), and _Generic-based IS_NOT_BIT_PRECISE static_asserts that no stdint.h type is defined via a bit-precise type. SafeC has no _BitInt type at all, so Val/WrongVal become named integer lanes (lo/hi i32 pair standing in for the 66-bit value, cf. ok_large-bit-int.sc): Val keeps the low 64 bits of 0x1FFFF'FFFF'FFFF'FFFF (2^65-1, all ones) split into two i32 lanes lo = -1 (bits 0..31) and hi = -1 (bits 32..63), with the top two bits (64..65) dropped; WrongVal keeps only the intmax_t-truncated low 64 bits, also -1, via a c_longlong lane. The preprocessor expected-error and the conversion expected-warning have no SafeC form and are dropped. IS_NOT_BIT_PRECISE becomes a kind-code helper returning 1 for every named stdint type (all are builtin scalar types here), preserving the 12 static_asserts as runtime checks. main is added (C test has none).
struct Lane3035 {
    lo: i32,
    hi: i32,
}

fn is_not_bit_precise_code(kind: i32) -> i32 {
    if (kind >= 1 && kind <= 12) { return 1; }
    return 0;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var val: Lane3035 = Lane3035 { lo: -1, hi: -1 };
    var wrong: c_longlong = -1;
    if (val.lo != -1) { bad += 1; }
    if (val.hi != -1) { bad += 1; }
    if (wrong != -1) { bad += 1; }
    var k: i32 = 1;
    while (k <= 12) {
        if (is_not_bit_precise_code(k) != 1) { bad += 1; }
        k += 1;
    }
    return bad;
}
