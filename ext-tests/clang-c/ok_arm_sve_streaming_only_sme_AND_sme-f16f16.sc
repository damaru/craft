// source: refs/rust/src/llvm-project/clang/test/Sema/AArch64/arm_sve_streaming_only_sme_AND_sme-f16f16.c
// tags: sema aarch64
// review: fixed restored the mangled c-note sentence (the "matrix is all 4... are kept" fragment) and named the C `test` -> `probe` rename
// c-note: (43 lines, 4 calls in test() repeated in
// c-note: test_streaming/test_streaming_compatible, 4 distinct builtins, 1 distinct
// c-note: argument-type pattern; families: svcvt/svcvtl x4). Properties: guard=""
// c-note: streaming_guard="sme,sme-f16f16" flags="streaming-only"
// c-note: The matrix is svcvt_f32/svcvtl_f32 in plain and _f16_x2 forms (all 1-arg on
// c-note: svfloat16_t), kept in full.
// c-note: SafeC has no SVE/SME vector types, no target features and no streaming
// c-note: attributes, so every C vector/scalar type is folded to an i32 scalar alias
// c-note: (use integer types where a pointer is not the point: ptr locals do not
// c-note: lower, so *_ptr_val become i32). All 4 distinct builtins are kept as
// c-note: `void` i32 stubs with one i32 parameter, and the C `test` (renamed
// c-note: `probe`, since `test` is reserved in SafeC) and
// c-note: test_streaming/test_streaming_compatible all call the same shapes
// c-note: (streaming/guard diagnostics are not reproduced; an ok_ test must check
// c-note: clean). main is added for run mode; the C test is -fsyntax-only.

type svfloat16_t = i32;

fn svcvt_f32(a0: i32) -> void {}
fn svcvt_f32_f16_x2(a0: i32) -> void {}
fn svcvtl_f32(a0: i32) -> void {}
fn svcvtl_f32_f16_x2(a0: i32) -> void {}

fn probe() -> void {
    var svfloat16_t_val: svfloat16_t = 0;
    svcvt_f32(svfloat16_t_val);
    svcvt_f32_f16_x2(svfloat16_t_val);
    svcvtl_f32(svfloat16_t_val);
    svcvtl_f32_f16_x2(svfloat16_t_val);
}

fn test_streaming() -> void {
    var svfloat16_t_val: svfloat16_t = 0;
    svcvt_f32(svfloat16_t_val);
    svcvt_f32_f16_x2(svfloat16_t_val);
    svcvtl_f32(svfloat16_t_val);
    svcvtl_f32_f16_x2(svfloat16_t_val);
}

fn test_streaming_compatible() -> void {
    var svfloat16_t_val: svfloat16_t = 0;
    svcvt_f32(svfloat16_t_val);
    svcvt_f32_f16_x2(svfloat16_t_val);
    svcvtl_f32(svfloat16_t_val);
    svcvtl_f32_f16_x2(svfloat16_t_val);
}

fn main() -> i32 {
    probe();
    test_streaming();
    test_streaming_compatible();
    return 0;
}
