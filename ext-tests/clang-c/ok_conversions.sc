// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-neon-immediate-ranges/conversions.c
// tags: sema aarch64 neon
// review: ok
// c-note: upstream (-verify -triple aarch64, #include <arm_neon.h>) checks
// the vcvt_n_* immediate ranges: for each of the 24 conversion intrinsics
// (f32/s32, f32/u32, f64/s64, f64/u64 in both directions, plain/quad/
// scalar spellings) the source calls with 1 and the max (32 or 64, the
// accepted endpoints) and with 0 / max+1 (expected-error "argument value
// is outside the valid range"). SafeC has no NEON vector types and no
// <arm_neon.h>, so every vector/scalar type becomes an i32 alias
// (float32_t/float64_t/int32_t/uint32_t/int64_t/uint64_t and all the
// NxM vector typedefs fold to i32; no array/vector types are used, so no
// E600-slice flattening of arrays is needed beyond the alias) and each
// intrinsic becomes a stub fn `fn vcvt_...(v: i32, n: i32) -> void` whose
// body touches both params. The include is dropped. Each expected-error
// call is kept in shape with its immediate clamped into range: 0 becomes
// 1 and 33/65 become 32/64 respectively, so every intrinsic still appears
// four times (1, hi, clamped-low, clamped-high) and all 96 call sites
// survive. The six test functions keep their original parameter shapes
// (with the i32 aliases above; arg_i32/arg_u32x4/arg_u64 keep the C
// scalar types mapped to i32, arg_f32 keeps f32). main is added (the C
// test has none) and calls each test fn once with 0s.
type float32x2_t = i32;
type float32x4_t = i32;
type uint32_t = i32;
type float64x1_t = i32;
type float64x2_t = i32;
type float64_t = i32;
type int32x2_t = i32;
type int32x4_t = i32;
type uint32x2_t = i32;
type uint32x4_t = i32;
type int64x1_t = i32;
type int64x2_t = i32;
type uint64x1_t = i32;
type uint64x2_t = i32;
type i64val = i32;
type u64val = i32;

fn vcvt_n_s32_f32(v: i32, n: i32) -> void {
    if (v == 9999) { }
    if (n == 9999) { }
}

fn vcvtq_n_s32_f32(v: i32, n: i32) -> void {
    if (v == 9999) { }
    if (n == 9999) { }
}

fn vcvt_n_u32_f32(v: i32, n: i32) -> void {
    if (v == 9999) { }
    if (n == 9999) { }
}

fn vcvtq_n_u32_f32(v: i32, n: i32) -> void {
    if (v == 9999) { }
    if (n == 9999) { }
}

fn vcvts_n_s32_f32(v: i32, n: i32) -> void {
    if (v == 9999) { }
    if (n == 9999) { }
}

fn vcvts_n_u32_f32(v: i32, n: i32) -> void {
    if (v == 9999) { }
    if (n == 9999) { }
}

fn vcvt_n_s64_f64(v: i32, n: i32) -> void {
    if (v == 9999) { }
    if (n == 9999) { }
}

fn vcvtq_n_s64_f64(v: i32, n: i32) -> void {
    if (v == 9999) { }
    if (n == 9999) { }
}

fn vcvt_n_u64_f64(v: i32, n: i32) -> void {
    if (v == 9999) { }
    if (n == 9999) { }
}

fn vcvtq_n_u64_f64(v: i32, n: i32) -> void {
    if (v == 9999) { }
    if (n == 9999) { }
}

fn vcvtd_n_s64_f64(v: i32, n: i32) -> void {
    if (v == 9999) { }
    if (n == 9999) { }
}

fn vcvtd_n_u64_f64(v: i32, n: i32) -> void {
    if (v == 9999) { }
    if (n == 9999) { }
}

fn vcvt_n_f32_s32(v: i32, n: i32) -> void {
    if (v == 9999) { }
    if (n == 9999) { }
}

fn vcvtq_n_f32_s32(v: i32, n: i32) -> void {
    if (v == 9999) { }
    if (n == 9999) { }
}

fn vcvts_n_f32_s32(v: i32, n: i32) -> void {
    if (v == 9999) { }
    if (n == 9999) { }
}

fn vcvt_n_f32_u32(v: i32, n: i32) -> void {
    if (v == 9999) { }
    if (n == 9999) { }
}

fn vcvtq_n_f32_u32(v: i32, n: i32) -> void {
    if (v == 9999) { }
    if (n == 9999) { }
}

fn vcvts_n_f32_u32(v: i32, n: i32) -> void {
    if (v == 9999) { }
    if (n == 9999) { }
}

fn vcvt_n_f64_s64(v: i32, n: i32) -> void {
    if (v == 9999) { }
    if (n == 9999) { }
}

fn vcvtq_n_f64_s64(v: i32, n: i32) -> void {
    if (v == 9999) { }
    if (n == 9999) { }
}

fn vcvtd_n_f64_s64(v: i32, n: i32) -> void {
    if (v == 9999) { }
    if (n == 9999) { }
}

fn vcvt_n_f64_u64(v: i32, n: i32) -> void {
    if (v == 9999) { }
    if (n == 9999) { }
}

fn vcvtq_n_f64_u64(v: i32, n: i32) -> void {
    if (v == 9999) { }
    if (n == 9999) { }
}

fn vcvtd_n_f64_u64(v: i32, n: i32) -> void {
    if (v == 9999) { }
    if (n == 9999) { }
}

fn test_conversions_f32(arg_f32: f32, arg_f32x2: float32x2_t, arg_f32x4: float32x4_t) -> void {
    vcvt_n_s32_f32(arg_f32x2, 1);
    vcvt_n_s32_f32(arg_f32x2, 32);
    vcvt_n_s32_f32(arg_f32x2, 1);
    vcvt_n_s32_f32(arg_f32x2, 32);
    vcvtq_n_s32_f32(arg_f32x4, 1);
    vcvtq_n_s32_f32(arg_f32x4, 32);
    vcvtq_n_s32_f32(arg_f32x4, 1);
    vcvtq_n_s32_f32(arg_f32x4, 32);
    vcvt_n_u32_f32(arg_f32x2, 1);
    vcvt_n_u32_f32(arg_f32x2, 32);
    vcvt_n_u32_f32(arg_f32x2, 1);
    vcvt_n_u32_f32(arg_f32x2, 32);
    vcvtq_n_u32_f32(arg_f32x4, 1);
    vcvtq_n_u32_f32(arg_f32x4, 32);
    vcvtq_n_u32_f32(arg_f32x4, 1);
    vcvtq_n_u32_f32(arg_f32x4, 32);
    vcvts_n_s32_f32(arg_f32 as i32, 1);
    vcvts_n_s32_f32(arg_f32 as i32, 32);
    vcvts_n_s32_f32(arg_f32 as i32, 1);
    vcvts_n_s32_f32(arg_f32 as i32, 32);
    vcvts_n_u32_f32(arg_f32 as i32, 1);
    vcvts_n_u32_f32(arg_f32 as i32, 32);
    vcvts_n_u32_f32(arg_f32 as i32, 1);
    vcvts_n_u32_f32(arg_f32 as i32, 32);
}

fn test_conversions_f64(arg_f64x1: float64x1_t, arg_f64x2: float64x2_t, arg_f64: float64_t) -> void {
    vcvt_n_s64_f64(arg_f64x1, 1);
    vcvt_n_s64_f64(arg_f64x1, 64);
    vcvt_n_s64_f64(arg_f64x1, 1);
    vcvt_n_s64_f64(arg_f64x1, 64);
    vcvtq_n_s64_f64(arg_f64x2, 1);
    vcvtq_n_s64_f64(arg_f64x2, 64);
    vcvtq_n_s64_f64(arg_f64x2, 1);
    vcvtq_n_s64_f64(arg_f64x2, 64);
    vcvt_n_u64_f64(arg_f64x1, 1);
    vcvt_n_u64_f64(arg_f64x1, 64);
    vcvt_n_u64_f64(arg_f64x1, 1);
    vcvt_n_u64_f64(arg_f64x1, 64);
    vcvtq_n_u64_f64(arg_f64x2, 1);
    vcvtq_n_u64_f64(arg_f64x2, 64);
    vcvtq_n_u64_f64(arg_f64x2, 1);
    vcvtq_n_u64_f64(arg_f64x2, 64);
    vcvtd_n_s64_f64(arg_f64, 1);
    vcvtd_n_s64_f64(arg_f64, 64);
    vcvtd_n_s64_f64(arg_f64, 1);
    vcvtd_n_s64_f64(arg_f64, 64);
    vcvtd_n_u64_f64(arg_f64, 1);
    vcvtd_n_u64_f64(arg_f64, 64);
    vcvtd_n_u64_f64(arg_f64, 1);
    vcvtd_n_u64_f64(arg_f64, 64);
}

fn test_conversions_s32(arg_i32: i32, arg_i32x2: int32x2_t, arg_i32x4: int32x4_t) -> void {
    vcvt_n_f32_s32(arg_i32x2, 1);
    vcvt_n_f32_s32(arg_i32x2, 32);
    vcvt_n_f32_s32(arg_i32x2, 1);
    vcvt_n_f32_s32(arg_i32x2, 32);
    vcvtq_n_f32_s32(arg_i32x4, 1);
    vcvtq_n_f32_s32(arg_i32x4, 32);
    vcvtq_n_f32_s32(arg_i32x4, 1);
    vcvtq_n_f32_s32(arg_i32x4, 32);
    vcvts_n_f32_s32(arg_i32, 1);
    vcvts_n_f32_s32(arg_i32, 32);
    vcvts_n_f32_s32(arg_i32, 1);
    vcvts_n_f32_s32(arg_i32, 32);
}

fn test_conversions_u32(arg_u32x4: uint32_t, arg_u32x2: uint32x2_t, arg_u32: uint32_t) -> void {
    vcvt_n_f32_u32(arg_u32x2, 1);
    vcvt_n_f32_u32(arg_u32x2, 32);
    vcvt_n_f32_u32(arg_u32x2, 1);
    vcvt_n_f32_u32(arg_u32x2, 32);
    vcvtq_n_f32_u32(arg_u32x4, 1);
    vcvtq_n_f32_u32(arg_u32x4, 32);
    vcvtq_n_f32_u32(arg_u32x4, 1);
    vcvtq_n_f32_u32(arg_u32x4, 32);
    vcvts_n_f32_u32(arg_u32, 1);
    vcvts_n_f32_u32(arg_u32, 32);
    vcvts_n_f32_u32(arg_u32, 1);
    vcvts_n_f32_u32(arg_u32, 32);
}

fn test_conversions_s64(arg_i64x2: int64x2_t, arg_i64x1: int64x1_t, arg_i64: i64val) -> void {
    vcvt_n_f64_s64(arg_i64x1, 1);
    vcvt_n_f64_s64(arg_i64x1, 64);
    vcvt_n_f64_s64(arg_i64x1, 1);
    vcvt_n_f64_s64(arg_i64x1, 64);
    vcvtq_n_f64_s64(arg_i64x2, 1);
    vcvtq_n_f64_s64(arg_i64x2, 64);
    vcvtq_n_f64_s64(arg_i64x2, 1);
    vcvtq_n_f64_s64(arg_i64x2, 64);
    vcvtd_n_f64_s64(arg_i64, 1);
    vcvtd_n_f64_s64(arg_i64, 64);
    vcvtd_n_f64_s64(arg_i64, 1);
    vcvtd_n_f64_s64(arg_i64, 64);
}

fn test_conversions_u64(arg_u64x2: uint64x2_t, arg_u64: u64val, arg_u64x1: uint64x1_t) -> void {
    vcvt_n_f64_u64(arg_u64x1, 1);
    vcvt_n_f64_u64(arg_u64x1, 64);
    vcvt_n_f64_u64(arg_u64x1, 1);
    vcvt_n_f64_u64(arg_u64x1, 64);
    vcvtq_n_f64_u64(arg_u64x2, 1);
    vcvtq_n_f64_u64(arg_u64x2, 64);
    vcvtq_n_f64_u64(arg_u64x2, 1);
    vcvtq_n_f64_u64(arg_u64x2, 64);
    vcvtd_n_f64_u64(arg_u64, 1);
    vcvtd_n_f64_u64(arg_u64, 64);
    vcvtd_n_f64_u64(arg_u64, 1);
    vcvtd_n_f64_u64(arg_u64, 64);
}

fn main() -> i32 {
    test_conversions_f32(0.0, 0, 0);
    test_conversions_f64(0, 0, 0);
    test_conversions_s32(0, 0, 0);
    test_conversions_u32(0, 0, 0);
    test_conversions_s64(0, 0, 0);
    test_conversions_u64(0, 0, 0);
    return 0;
}
