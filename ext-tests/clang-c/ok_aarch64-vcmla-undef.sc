// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-vcmla-undef.c
// tags: sema aarch64
// review: ok
// c-note: upstream expects "call to undeclared function" for every vcmla_*
// call: these f64 forms do not exist for the target, so all twenty calls are
// errors. arm_neon.h is not in the supported header set and SafeC has no NEON
// vector types, so each vector argument is modelled as an f64 scalar and a
// local stub with the intrinsic's real name is declared to keep every call
// well formed (the undeclared-function diagnostic is not reproduced). The
// 3-argument forms take three f64; the lane forms take three f64 and an i32
// lane. `test` is a reserved word in SafeC, so the function is test_vcmla.
// main is added for the run-mode area.
fn vcmla_f64(a: f64, b: f64, c: f64) -> void {}

fn vcmla_lane_f64(a: f64, b: f64, c: f64, l: i32) -> void {}

fn vcmla_laneq_f64(a: f64, b: f64, c: f64, l: i32) -> void {}

fn vcmlaq_lane_f64(a: f64, b: f64, c: f64, l: i32) -> void {}

fn vcmlaq_laneq_f64(a: f64, b: f64, c: f64, l: i32) -> void {}

fn vcmla_rot90_f64(a: f64, b: f64, c: f64) -> void {}

fn vcmla_rot90_lane_f64(a: f64, b: f64, c: f64, l: i32) -> void {}

fn vcmla_rot90_laneq_f64(a: f64, b: f64, c: f64, l: i32) -> void {}

fn vcmlaq_rot90_lane_f64(a: f64, b: f64, c: f64, l: i32) -> void {}

fn vcmlaq_rot90_laneq_f64(a: f64, b: f64, c: f64, l: i32) -> void {}

fn vcmla_rot180_f64(a: f64, b: f64, c: f64) -> void {}

fn vcmla_rot180_lane_f64(a: f64, b: f64, c: f64, l: i32) -> void {}

fn vcmla_rot180_laneq_f64(a: f64, b: f64, c: f64, l: i32) -> void {}

fn vcmlaq_rot180_lane_f64(a: f64, b: f64, c: f64, l: i32) -> void {}

fn vcmlaq_rot180_laneq_f64(a: f64, b: f64, c: f64, l: i32) -> void {}

fn vcmla_rot270_f64(a: f64, b: f64, c: f64) -> void {}

fn vcmla_rot270_lane_f64(a: f64, b: f64, c: f64, l: i32) -> void {}

fn vcmla_rot270_laneq_f64(a: f64, b: f64, c: f64, l: i32) -> void {}

fn vcmlaq_rot270_lane_f64(a: f64, b: f64, c: f64, l: i32) -> void {}

fn vcmlaq_rot270_laneq_f64(a: f64, b: f64, c: f64, l: i32) -> void {}

fn test_vcmla(v1f64: f64, v2f64: f64) -> void {
    vcmla_f64(v1f64, v1f64, v1f64);
    vcmla_lane_f64(v1f64, v1f64, v1f64, 0);
    vcmla_laneq_f64(v1f64, v1f64, v2f64, 0);
    vcmlaq_lane_f64(v2f64, v2f64, v1f64, 0);
    vcmlaq_laneq_f64(v2f64, v2f64, v2f64, 0);

    vcmla_rot90_f64(v1f64, v1f64, v1f64);
    vcmla_rot90_lane_f64(v1f64, v1f64, v1f64, 0);
    vcmla_rot90_laneq_f64(v1f64, v1f64, v2f64, 0);
    vcmlaq_rot90_lane_f64(v2f64, v2f64, v1f64, 0);
    vcmlaq_rot90_laneq_f64(v2f64, v2f64, v2f64, 0);

    vcmla_rot180_f64(v1f64, v1f64, v1f64);
    vcmla_rot180_lane_f64(v1f64, v1f64, v1f64, 0);
    vcmla_rot180_laneq_f64(v1f64, v1f64, v2f64, 0);
    vcmlaq_rot180_lane_f64(v2f64, v2f64, v1f64, 0);
    vcmlaq_rot180_laneq_f64(v2f64, v2f64, v2f64, 0);

    vcmla_rot270_f64(v1f64, v1f64, v1f64);
    vcmla_rot270_lane_f64(v1f64, v1f64, v1f64, 0);
    vcmla_rot270_laneq_f64(v1f64, v1f64, v2f64, 0);
    vcmlaq_rot270_lane_f64(v2f64, v2f64, v1f64, 0);
    vcmlaq_rot270_laneq_f64(v1f64, v1f64, v2f64, 0);
}

fn main() -> i32 {
    test_vcmla(1.0, 2.0);
    return 0;
}
