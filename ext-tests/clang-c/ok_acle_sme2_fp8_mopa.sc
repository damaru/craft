// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-fp8-intrinsics/acle_sme2_fp8_mopa.c
// tags: sema aarch64
// review: ok
// c-note: The upstream file expects `needs target feature sme,sme-f8f16` /
// `sme-f8f32` errors for these SME2 fp8 intrinsics. SafeC has no AArch64
// scalable-vector types and no ACLE intrinsics, so every sv type is an i32
// alias and each intrinsic is a stand-in fn with the same name and arity that
// does nothing. The `__arm_streaming __arm_inout("za")` attributes are dropped.
// The test still has the same call shapes. main is added for the run-mode area.
type svbool_t = i32;
type svmfloat8_t = i32;
type fpm_t = i32;

fn svmopa_za16_mf8_m_fpm(slice: i32, pn: svbool_t, pm: svbool_t, zn: svmfloat8_t, zm: svmfloat8_t, fpmr: fpm_t) -> void {
}

fn svmopa_za32_mf8_m_fpm(slice: i32, pn: svbool_t, pm: svbool_t, zn: svmfloat8_t, zm: svmfloat8_t, fpmr: fpm_t) -> void {
}

fn test_features(pn: svbool_t, pm: svbool_t, zn: svmfloat8_t, zm: svmfloat8_t, fpmr: fpm_t) -> void {
    svmopa_za16_mf8_m_fpm(0, pn, pm, zn, zm, fpmr);
    svmopa_za32_mf8_m_fpm(0, pn, pm, zn, zm, fpmr);
}

fn main() -> i32 {
    test_features(0, 0, 0, 0, 0);
    return 0;
}
