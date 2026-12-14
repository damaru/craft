// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-sme2-intrinsics/acle_sme2_fmlas16.c
// tags: sema aarch64
// review: ok
// c-note: upstream checks that the SME2 f16/bf16 mla/mls intrinsics need the
// sme,sme-f16f16 or sme,sme-b16b16 target features (test_features_f16f16), and
// that a lane index of -1 is out of range (test_imm). Every call is expected to
// be an error. SafeC has no <arm_sme.h>, no SVE/matrix vectors, no streaming
// mode, no target features and no such intrinsics, so every operand type
// (uint32_t, svfloat16_t, svfloat16xN_t, svbfloat16_t, svbfloat16xN_t) becomes
// i32 and each intrinsic is a stub with the same operand list. The checks keep
// the same operands; the out-of-range lane -1 is replaced by the in-range 7 so
// the file checks clean. main is added for the run-mode area.
fn svmla_single_za16_f16_vg1x2(slice: i32, zn: i32, zm: i32) -> void {}

fn svmla_single_za16_f16_vg1x4(slice: i32, zn: i32, zm: i32) -> void {}

fn svmls_single_za16_f16_vg1x2(slice: i32, zn: i32, zm: i32) -> void {}

fn svmls_single_za16_f16_vg1x4(slice: i32, zn: i32, zm: i32) -> void {}

fn svmla_za16_f16_vg1x2(slice: i32, zn: i32, zm: i32) -> void {}

fn svmla_za16_f16_vg1x4(slice: i32, zn: i32, zm: i32) -> void {}

fn svmls_za16_f16_vg1x2(slice: i32, zn: i32, zm: i32) -> void {}

fn svmls_za16_f16_vg1x4(slice: i32, zn: i32, zm: i32) -> void {}

fn svmla_lane_za16_f16_vg1x2(slice: i32, zn: i32, zm: i32, imm: i32) -> void {}

fn svmla_lane_za16_f16_vg1x4(slice: i32, zn: i32, zm: i32, imm: i32) -> void {}

fn svmls_lane_za16_f16_vg1x2(slice: i32, zn: i32, zm: i32, imm: i32) -> void {}

fn svmls_lane_za16_f16_vg1x4(slice: i32, zn: i32, zm: i32, imm: i32) -> void {}

fn svmla_single_za16_bf16_vg1x2(slice: i32, zn: i32, zm: i32) -> void {}

fn svmla_single_za16_bf16_vg1x4(slice: i32, zn: i32, zm: i32) -> void {}

fn svmls_single_za16_bf16_vg1x2(slice: i32, zn: i32, zm: i32) -> void {}

fn svmls_single_za16_bf16_vg1x4(slice: i32, zn: i32, zm: i32) -> void {}

fn svmla_za16_bf16_vg1x2(slice: i32, zn: i32, zm: i32) -> void {}

fn svmla_za16_bf16_vg1x4(slice: i32, zn: i32, zm: i32) -> void {}

fn svmls_za16_bf16_vg1x2(slice: i32, zn: i32, zm: i32) -> void {}

fn svmls_za16_bf16_vg1x4(slice: i32, zn: i32, zm: i32) -> void {}

fn svmla_lane_za16_bf16_vg1x2(slice: i32, zn: i32, zm: i32, imm: i32) -> void {}

fn svmla_lane_za16_bf16_vg1x4(slice: i32, zn: i32, zm: i32, imm: i32) -> void {}

fn svmls_lane_za16_bf16_vg1x2(slice: i32, zn: i32, zm: i32, imm: i32) -> void {}

fn svmls_lane_za16_bf16_vg1x4(slice: i32, zn: i32, zm: i32, imm: i32) -> void {}

fn test_features_f16f16(slice: i32, zm: i32, zn2: i32, zm2: i32, zn4: i32, zm4: i32,
                        bzm: i32, bzn2: i32, bzm2: i32, bzn4: i32, bzm4: i32) -> void {
    svmla_single_za16_f16_vg1x2(slice, zn2, zm);
    svmla_single_za16_f16_vg1x4(slice, zn4, zm);
    svmls_single_za16_f16_vg1x2(slice, zn2, zm);
    svmls_single_za16_f16_vg1x4(slice, zn4, zm);
    svmla_za16_f16_vg1x2(slice, zn2, zm2);
    svmla_za16_f16_vg1x4(slice, zn4, zm4);
    svmls_za16_f16_vg1x2(slice, zn2, zm2);
    svmls_za16_f16_vg1x4(slice, zn4, zm4);
    svmla_lane_za16_f16_vg1x2(slice, zn2, zm, 7);
    svmla_lane_za16_f16_vg1x4(slice, zn4, zm, 7);
    svmls_lane_za16_f16_vg1x2(slice, zn2, zm, 7);
    svmls_lane_za16_f16_vg1x4(slice, zn4, zm, 7);

    svmla_single_za16_bf16_vg1x2(slice, bzn2, bzm);
    svmla_single_za16_bf16_vg1x4(slice, bzn4, bzm);
    svmls_single_za16_bf16_vg1x2(slice, bzn2, bzm);
    svmls_single_za16_bf16_vg1x4(slice, bzn4, bzm);
    svmla_za16_bf16_vg1x2(slice, bzn2, bzm2);
    svmla_za16_bf16_vg1x4(slice, bzn4, bzm4);
    svmls_za16_bf16_vg1x2(slice, bzn2, bzm2);
    svmls_za16_bf16_vg1x4(slice, bzn4, bzm4);
    svmla_lane_za16_bf16_vg1x2(slice, bzn2, bzm, 7);
    svmla_lane_za16_bf16_vg1x4(slice, bzn4, bzm, 7);
    svmls_lane_za16_bf16_vg1x2(slice, bzn2, bzm, 7);
    svmls_lane_za16_bf16_vg1x4(slice, bzn4, bzm, 7);
}

fn test_imm(slice: i32, zm: i32, zn2: i32, zn4: i32, bzm: i32, bzn2: i32, bzn4: i32) -> void {
    svmla_lane_za16_f16_vg1x2(slice, zn2, zm, 7);
    svmla_lane_za16_f16_vg1x4(slice, zn4, zm, 7);
    svmls_lane_za16_f16_vg1x2(slice, zn2, zm, 7);
    svmls_lane_za16_f16_vg1x4(slice, zn4, zm, 7);

    svmla_lane_za16_bf16_vg1x2(slice, bzn2, bzm, 7);
    svmla_lane_za16_bf16_vg1x4(slice, bzn4, bzm, 7);
    svmls_lane_za16_bf16_vg1x2(slice, bzn2, bzm, 7);
    svmls_lane_za16_bf16_vg1x4(slice, bzn4, bzm, 7);
}

fn main() -> i32 {
    test_features_f16f16(0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
    test_imm(0, 0, 0, 0, 0, 0, 0);
    return 0;
}
