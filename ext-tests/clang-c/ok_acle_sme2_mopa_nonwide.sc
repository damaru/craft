// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-sme2-intrinsics/acle_sme2_mopa_nonwide.c
// tags: sema aarch64
// review: ok
// c-note: The upstream file expects `needs target feature sme,sme-b16b16` /
// `sme-f16f16` errors plus out-of-range immediate errors for these SME2
// intrinsics. SafeC has no AArch64 scalable-vector types or ACLE intrinsics, so
// each sv type is an i32 alias and each intrinsic is a stand-in fn with the same
// name and arity. The out-of-range immediates (-1) stay as ordinary i32
// arguments, so the call shapes are preserved without the target checks. The
// `__arm_streaming __arm_inout("za")` attributes are dropped. main is added.
type svbool_t = i32;
type svfloat16_t = i32;
type svbfloat16_t = i32;

fn svmopa_za16_bf16_m(slice: i32, pn: svbool_t, pm: svbool_t, znb: svbfloat16_t, zmb: svbfloat16_t) -> void {
}

fn svmops_za16_bf16_m(slice: i32, pn: svbool_t, pm: svbool_t, znb: svbfloat16_t, zmb: svbfloat16_t) -> void {
}

fn svmopa_za16_f16_m(slice: i32, pn: svbool_t, pm: svbool_t, zn: svfloat16_t, zm: svfloat16_t) -> void {
}

fn svmops_za16_f16_m(slice: i32, pn: svbool_t, pm: svbool_t, zn: svfloat16_t, zm: svfloat16_t) -> void {
}

fn test_features(pn: svbool_t, pm: svbool_t, zn: svfloat16_t, zm: svfloat16_t, znb: svbfloat16_t, zmb: svbfloat16_t) -> void {
    svmopa_za16_bf16_m(0, pn, pm, znb, zmb);
    svmops_za16_bf16_m(0, pn, pm, znb, zmb);
    svmopa_za16_f16_m(0, pn, pm, zn, zm);
    svmops_za16_f16_m(0, pn, pm, zn, zm);
}

fn test_imm(pn: svbool_t, pm: svbool_t, zn: svfloat16_t, zm: svfloat16_t, znb: svbfloat16_t, zmb: svbfloat16_t) -> void {
    svmopa_za16_bf16_m(-1, pn, pm, znb, zmb);
    svmops_za16_bf16_m(-1, pn, pm, znb, zmb);
    svmopa_za16_f16_m(-1, pn, pm, zn, zm);
    svmops_za16_f16_m(-1, pn, pm, zn, zm);
}

fn main() -> i32 {
    test_features(0, 0, 0, 0, 0, 0);
    test_imm(0, 0, 0, 0, 0, 0);
    return 0;
}
