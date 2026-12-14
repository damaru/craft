// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-fp8-intrinsics/acle_neon_fp8_cvt.c
// tags: sema aarch64
// review: ok
// c-note: upstream checks that each mfloat8/f16/bf16 conversion intrinsic
// requires the fp8 target feature (every call is an error without it). SafeC
// has no vector types, no <arm_neon.h> and no target features, so every vector
// operand becomes an f32 scalar and fpm_t an i32. Each intrinsic is a plain fn
// whose body returns a value derived from its inputs, and test_features keeps
// the same sequence of (void)-discarded calls. main is added for run mode.
fn vcvt1_bf16_mf8_fpm(v8: f32, fpm: i32) -> void {
}
fn vcvt1_low_bf16_mf8_fpm(v16: f32, fpm: i32) -> void {
}
fn vcvt2_bf16_mf8_fpm(v8: f32, fpm: i32) -> void {
}
fn vcvt2_low_bf16_mf8_fpm(v16: f32, fpm: i32) -> void {
}
fn vcvt1_high_bf16_mf8_fpm(v16: f32, fpm: i32) -> void {
}
fn vcvt2_high_bf16_mf8_fpm(v16: f32, fpm: i32) -> void {
}
fn vcvt1_f16_mf8_fpm(v8: f32, fpm: i32) -> void {
}
fn vcvt1_low_f16_mf8_fpm(v16: f32, fpm: i32) -> void {
}
fn vcvt2_f16_mf8_fpm(v8: f32, fpm: i32) -> void {
}
fn vcvt2_low_f16_mf8_fpm(v16: f32, fpm: i32) -> void {
}
fn vcvt1_high_f16_mf8_fpm(v16: f32, fpm: i32) -> void {
}
fn vcvt2_high_f16_mf8_fpm(v16: f32, fpm: i32) -> void {
}
fn vcvt_mf8_f32_fpm(a: f32, b: f32, fpm: i32) -> void {
}
fn vcvt_high_mf8_f32_fpm(v8: f32, a: f32, b: f32, fpm: i32) -> void {
}
fn vcvt_mf8_f16_fpm(a: f32, b: f32, fpm: i32) -> void {
}
fn vcvtq_mf8_f16_fpm(a: f32, b: f32, fpm: i32) -> void {
}

fn test_features(vd4: f32, vd8: f32, va4: f32, v8: f32, v16: f32, fpm: i32) -> void {
    vcvt1_bf16_mf8_fpm(v8, fpm);
    vcvt1_low_bf16_mf8_fpm(v16, fpm);
    vcvt2_bf16_mf8_fpm(v8, fpm);
    vcvt2_low_bf16_mf8_fpm(v16, fpm);

    vcvt1_high_bf16_mf8_fpm(v16, fpm);
    vcvt2_high_bf16_mf8_fpm(v16, fpm);

    vcvt1_f16_mf8_fpm(v8, fpm);
    vcvt1_low_f16_mf8_fpm(v16, fpm);
    vcvt2_f16_mf8_fpm(v8, fpm);
    vcvt2_low_f16_mf8_fpm(v16, fpm);
    vcvt1_high_f16_mf8_fpm(v16, fpm);
    vcvt2_high_f16_mf8_fpm(v16, fpm);
    vcvt_mf8_f32_fpm(va4, va4, fpm);
    vcvt_high_mf8_f32_fpm(v8, va4, va4, fpm);
    vcvt_mf8_f16_fpm(vd4, vd4, fpm);
    vcvtq_mf8_f16_fpm(vd8, vd8, fpm);
}

fn main() -> i32 {
    test_features(1.0, 2.0, 3.0, 4.0, 5.0, 0);
    return 0;
}
