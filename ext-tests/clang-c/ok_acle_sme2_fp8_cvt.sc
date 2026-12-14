// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-fp8-intrinsics/acle_sme2_fp8_cvt.c
// tags: sema aarch64
// review: ok
// c-note: upstream expects "needs target feature sme,sme2,fp8" on every call.
// arm_sve.h is not in the supported header set and SafeC has no SVE/FP8 types,
// so every vector argument (and fpm_t) is modelled as an i32 scalar, the
// __arm_streaming attribute is dropped, and a stub named after each intrinsic
// is declared so the calls stay well formed (the target-feature diagnostic is
// not reproduced). main is added for the run-mode area.
fn svcvtl1_f16_mf8_x2_fpm(a: i32, fpm: i32) -> void {}

fn svcvtl2_f16_mf8_x2_fpm(a: i32, fpm: i32) -> void {}

fn svcvtl1_bf16_mf8_x2_fpm(a: i32, fpm: i32) -> void {}

fn svcvtl2_bf16_mf8_x2_fpm(a: i32, fpm: i32) -> void {}

fn svcvt1_f16_mf8_x2_fpm(a: i32, fpm: i32) -> void {}

fn svcvt2_f16_mf8_x2_fpm(a: i32, fpm: i32) -> void {}

fn svcvt1_bf16_mf8_x2_fpm(a: i32, fpm: i32) -> void {}

fn svcvt2_bf16_mf8_x2_fpm(a: i32, fpm: i32) -> void {}

fn svcvt_mf8_f16_x2_fpm(a: i32, fpm: i32) -> void {}

fn svcvt_mf8_bf16_x2_fpm(a: i32, fpm: i32) -> void {}

fn svcvt_mf8_f32_x4_fpm(a: i32, fpm: i32) -> void {}

fn svcvtn_mf8_f32_x4_fpm(a: i32, fpm: i32) -> void {}

fn test_features_sme2_fp8(zn: i32, znf16: i32, znbf16: i32, znf32: i32, fpmr: i32) -> void {
    svcvtl1_f16_mf8_x2_fpm(zn, fpmr);
    svcvtl2_f16_mf8_x2_fpm(zn, fpmr);
    svcvtl1_bf16_mf8_x2_fpm(zn, fpmr);
    svcvtl2_bf16_mf8_x2_fpm(zn, fpmr);

    svcvt1_f16_mf8_x2_fpm(zn, fpmr);
    svcvt2_f16_mf8_x2_fpm(zn, fpmr);
    svcvt1_bf16_mf8_x2_fpm(zn, fpmr);
    svcvt2_bf16_mf8_x2_fpm(zn, fpmr);

    svcvt_mf8_f16_x2_fpm(znf16, fpmr);
    svcvt_mf8_bf16_x2_fpm(znbf16, fpmr);
    svcvt_mf8_f32_x4_fpm(znf32, fpmr);
    svcvtn_mf8_f32_x4_fpm(znf32, fpmr);
}

fn main() -> i32 {
    test_features_sme2_fp8(1, 2, 3, 4, 5);
    return 0;
}
