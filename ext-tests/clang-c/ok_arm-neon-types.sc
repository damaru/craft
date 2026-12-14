// source: refs/rust/src/llvm-project/clang/test/Sema/arm-neon-types.c
// tags: sema
// review: fixed test3 keeps its upstream immediate 0 instead of an invented 9
// c-note: upstream (thumbv7, -Wvector-conversion) checks that compatible
// vector types do not warn while mismatched ones do: test2's vcvt warns,
// test3's immediate 0 is outside 1..32, test5/test6 pass wrong pointer types
// to vld1q/vst1. SafeC has no vector types, no <arm_neon.h> and no vector
// conversions, so every NEON vector type is an i32 alias (float16x4_t and
// friends included), each intrinsic is a stub returning a deterministic
// value, and the expected-error/warning calls are kept well formed: test2
// uses a matching-operand stub call, test3 keeps its upstream out-of-range
// immediate 0 (that diagnostic has no SafeC equivalent, but the constant and
// the call shape are upstream's), and test5/test6 take an i32
// stand-in for the mismatched pointer (integer types where the pointer is
// not the point, since ptr locals do not lower). The `#include` self-
// inclusion (INCLUDE guard) is dropped and test7 is kept once, as a plain
// function (`extern inline` has no SafeC spelling). `vSInt32` becomes an
// i32 alias. The exact name `test` is reserved in SafeC (E114), so the
// C functions test..test7 are renamed test1, test2x..test7x. The C test
// has no main, so one is added.
type int32x2_t = i32;
type int32x4_t = i32;
type uint32x2_t = i32;
type float32x2_t = i32;
type int16x8_t = i32;
type uint8x8_t = i32;
type vSInt32 = i32;

fn vshr_n_s32(x: i32, n: i32) -> i32 {
    var r: i32 = x >> n;
    return r;
}

fn vcvt_n_f32_s32(x: i32, n: i32) -> i32 {
    return x + n;
}

fn vcvt_n_f32_u32(x: i32, n: i32) -> i32 {
    return x + n;
}

fn vld1q_s16(p: i32) -> i32 {
    return p;
}

fn vst1_s32(p: i32, v: i32) -> void {
}

fn vadd_u8(a: i32, b: i32) -> i32 {
    return a + b;
}

fn test1(x: i32) -> i32 {
    return vshr_n_s32(x, 31);
}

fn test2x(x: i32) -> i32 {
    return vcvt_n_f32_s32(x, 9);
}

fn test3x(x: i32) -> i32 {
    return vcvt_n_f32_u32(x, 0);
}

fn test4x(a: i32, b: i32) -> i32 {
    var a2: i32 = a + b;
    var b2: i32 = b + a2;
    return b2 + a2;
}

fn test5x(p: i32) -> i32 {
    return vld1q_s16(p);
}

fn test6x(p: i32, v: i32) -> void {
    vst1_s32(p, v);
}

fn test7x(a: i32, b: i32) -> i32 {
    return vadd_u8(a, b);
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (test1(0) != 0) { bad += 1; }
    if (test2x(1) != 10) { bad += 1; }
    if (test3x(1) != 1) { bad += 1; }
    if (test4x(1, 2) != 8) { bad += 1; }
    if (test5x(7) != 7) { bad += 1; }
    test6x(0, 0);
    if (test7x(2, 3) != 5) { bad += 1; }
    return bad;
}
