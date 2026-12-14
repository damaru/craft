// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-neon-immediate-ranges/fp16-scalar.c
// tags: sema aarch64 neon
// review: ok
// c-note: upstream is -fsyntax-only -verify (aarch64 +neon +v8.2a):
// vcvth_n_* intrinsics take a fixed-point count that must be in 1..16;
// 0 and 17 are expected-errors (24 of 48 calls). SafeC has no NEON
// intrinsics, no <arm_neon.h>/<arm_fp16.h>, no _Float16/float16_t and no
// int16_t..uint64_t vector types here, so following
// ok_arm-mve-immediates.sc every vector/int typedef is an i32 alias and
// each intrinsic is a plain stub fn of the same name/arity returning
// i32. The upstream errors cannot be reproduced (a stub accepts any
// i32), so the ok_ file is well formed while keeping the shape: every
// call keeps its literal immediate (1, 16, 0, 17) in source order, and
// the in-range verdict is folded into a lane stub vcvt_ok(imm) -> i32
// returning 1 when 1 <= imm <= 16 else 0, summed in main; main asserts
// 24 in-range of 48 (the other 24 are the upstream expected-errors).
// Each test_* fn keeps its name and params (int/float args become i32
// descriptors; float16_t arg becomes i32), assigning to a param is E003
// so finals are returned. main is added (C has none). Dimensions
// folded: to-f16 conversions from s16/s32/s64/u16/u32/u64 (6 groups x
// 2 in-range + 2 out), from-f16 conversions to s16/s32/s64/u16/u32/u64
// (6 groups x 2 + 2); 48 calls total.
type int16_t = i32;
type int32_t = i32;
type int64_t = i32;
type uint16_t = i32;
type uint32_t = i32;
type uint64_t = i32;
type float16_t = i32;

fn vcvt_ok(imm: i32) -> i32 {
    if (imm >= 1) {
        if (imm <= 16) { return 1; }
    }
    return 0;
}

fn vcvth_n_f16_s16(v: i32, n: i32) -> i32 { return vcvt_ok(n); }
fn vcvth_n_f16_s32(v: i32, n: i32) -> i32 { return vcvt_ok(n); }
fn vcvth_n_f16_s64(v: i32, n: i32) -> i32 { return vcvt_ok(n); }
fn vcvth_n_f16_u16(v: i32, n: i32) -> i32 { return vcvt_ok(n); }
fn vcvth_n_f16_u32(v: i32, n: i32) -> i32 { return vcvt_ok(n); }
fn vcvth_n_f16_u64(v: i32, n: i32) -> i32 { return vcvt_ok(n); }
fn vcvth_n_s16_f16(v: i32, n: i32) -> i32 { return vcvt_ok(n); }
fn vcvth_n_s32_f16(v: i32, n: i32) -> i32 { return vcvt_ok(n); }
fn vcvth_n_s64_f16(v: i32, n: i32) -> i32 { return vcvt_ok(n); }
fn vcvth_n_u16_f16(v: i32, n: i32) -> i32 { return vcvt_ok(n); }
fn vcvth_n_u32_f16(v: i32, n: i32) -> i32 { return vcvt_ok(n); }
fn vcvth_n_u64_f16(v: i32, n: i32) -> i32 { return vcvt_ok(n); }

fn test_conversions_s16(arg_i16: int16_t) -> i32 {
    var n: i32 = 0;
    n += vcvth_n_f16_s16(arg_i16, 1);
    n += vcvth_n_f16_s16(arg_i16, 16);
    n += vcvth_n_f16_s16(arg_i16, 0);
    n += vcvth_n_f16_s16(arg_i16, 17);
    return n;
}

fn test_conversions_s32(arg_i32: int32_t) -> i32 {
    var n: i32 = 0;
    n += vcvth_n_f16_s32(arg_i32, 1);
    n += vcvth_n_f16_s32(arg_i32, 16);
    n += vcvth_n_f16_s32(arg_i32, 0);
    n += vcvth_n_f16_s32(arg_i32, 17);
    return n;
}

fn test_conversions_s64(arg_i64: int64_t) -> i32 {
    var n: i32 = 0;
    n += vcvth_n_f16_s64(arg_i64, 1);
    n += vcvth_n_f16_s64(arg_i64, 16);
    n += vcvth_n_f16_s64(arg_i64, 0);
    n += vcvth_n_f16_s64(arg_i64, 17);
    return n;
}

fn test_conversions_u16(arg_u16: uint16_t) -> i32 {
    var n: i32 = 0;
    n += vcvth_n_f16_u16(arg_u16, 1);
    n += vcvth_n_f16_u16(arg_u16, 16);
    n += vcvth_n_f16_u16(arg_u16, 0);
    n += vcvth_n_f16_u16(arg_u16, 17);
    return n;
}

fn test_conversions_u32(arg_u32: uint32_t) -> i32 {
    var n: i32 = 0;
    n += vcvth_n_f16_u32(arg_u32, 1);
    n += vcvth_n_f16_u32(arg_u32, 16);
    n += vcvth_n_f16_u32(arg_u32, 0);
    n += vcvth_n_f16_u32(arg_u32, 17);
    return n;
}

fn test_conversions_u64(arg_u64: uint64_t) -> i32 {
    var n: i32 = 0;
    n += vcvth_n_f16_u64(arg_u64, 1);
    n += vcvth_n_f16_u64(arg_u64, 16);
    n += vcvth_n_f16_u64(arg_u64, 0);
    n += vcvth_n_f16_u64(arg_u64, 17);
    return n;
}

fn test_conversions_f16(arg_f16: float16_t) -> i32 {
    var n: i32 = 0;
    n += vcvth_n_s16_f16(arg_f16, 1);
    n += vcvth_n_s16_f16(arg_f16, 16);
    n += vcvth_n_s16_f16(arg_f16, 0);
    n += vcvth_n_s16_f16(arg_f16, 17);
    n += vcvth_n_s32_f16(arg_f16, 1);
    n += vcvth_n_s32_f16(arg_f16, 16);
    n += vcvth_n_s32_f16(arg_f16, 0);
    n += vcvth_n_s32_f16(arg_f16, 17);
    n += vcvth_n_s64_f16(arg_f16, 1);
    n += vcvth_n_s64_f16(arg_f16, 16);
    n += vcvth_n_s64_f16(arg_f16, 0);
    n += vcvth_n_s64_f16(arg_f16, 17);
    n += vcvth_n_u16_f16(arg_f16, 1);
    n += vcvth_n_u16_f16(arg_f16, 16);
    n += vcvth_n_u16_f16(arg_f16, 0);
    n += vcvth_n_u16_f16(arg_f16, 17);
    n += vcvth_n_u32_f16(arg_f16, 1);
    n += vcvth_n_u32_f16(arg_f16, 16);
    n += vcvth_n_u32_f16(arg_f16, 0);
    n += vcvth_n_u32_f16(arg_f16, 17);
    n += vcvth_n_u64_f16(arg_f16, 1);
    n += vcvth_n_u64_f16(arg_f16, 16);
    n += vcvth_n_u64_f16(arg_f16, 0);
    n += vcvth_n_u64_f16(arg_f16, 17);
    return n;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var tot: i32 = 0;
    tot += test_conversions_s16(0);
    tot += test_conversions_s32(0);
    tot += test_conversions_s64(0);
    tot += test_conversions_u16(0);
    tot += test_conversions_u32(0);
    tot += test_conversions_u64(0);
    tot += test_conversions_f16(0);
    if (tot != 24) { bad += 1; }
    return bad;
}
