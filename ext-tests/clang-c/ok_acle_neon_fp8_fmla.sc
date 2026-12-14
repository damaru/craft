// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-fp8-intrinsics/acle_neon_fp8_fmla.c
// tags: sema aarch64
// review: ok
// c-note: upstream expects a diagnostic on every call: either "requires target
// feature 'fp8fma'" or "argument value -1 is outside the valid range". arm_neon.h
// is not in the supported header set and SafeC has no NEON/mf8 types, so every
// vector argument (and fpm_t) is modelled as an i32 scalar, the lane index
// stays an i32 (including -1), and a stub named after each intrinsic is
// declared so the calls stay well formed. `(void) call;` becomes the bare call
// statement. main is added for the run-mode area.
fn vmlalbq_f16_mf8_fpm(a: i32, u: i32, v: i32, fpm: i32) -> void {}

fn vmlaltq_f16_mf8_fpm(a: i32, u: i32, v: i32, fpm: i32) -> void {}

fn vmlallbbq_f32_mf8_fpm(b: i32, u: i32, v: i32, fpm: i32) -> void {}

fn vmlallbtq_f32_mf8_fpm(b: i32, u: i32, v: i32, fpm: i32) -> void {}

fn vmlalltbq_f32_mf8_fpm(b: i32, u: i32, v: i32, fpm: i32) -> void {}

fn vmlallttq_f32_mf8_fpm(b: i32, u: i32, v: i32, fpm: i32) -> void {}

fn vmlalbq_lane_f16_mf8_fpm(d: i32, a: i32, b: i32, l: i32, fpm: i32) -> void {}

fn vmlalbq_laneq_f16_mf8_fpm(d: i32, a: i32, b: i32, l: i32, fpm: i32) -> void {}

fn vmlaltq_lane_f16_mf8_fpm(d: i32, a: i32, b: i32, l: i32, fpm: i32) -> void {}

fn vmlaltq_laneq_f16_mf8_fpm(d: i32, a: i32, b: i32, l: i32, fpm: i32) -> void {}

fn vmlallbbq_lane_f32_mf8_fpm(c: i32, a: i32, b: i32, l: i32, fpm: i32) -> void {}

fn vmlallbbq_laneq_f32_mf8_fpm(c: i32, a: i32, b: i32, l: i32, fpm: i32) -> void {}

fn vmlallbtq_lane_f32_mf8_fpm(c: i32, a: i32, b: i32, l: i32, fpm: i32) -> void {}

fn vmlallbtq_laneq_f32_mf8_fpm(c: i32, a: i32, b: i32, l: i32, fpm: i32) -> void {}

fn vmlalltbq_lane_f32_mf8_fpm(c: i32, a: i32, b: i32, l: i32, fpm: i32) -> void {}

fn vmlalltbq_laneq_f32_mf8_fpm(c: i32, a: i32, b: i32, l: i32, fpm: i32) -> void {}

fn vmlallttq_lane_f32_mf8_fpm(c: i32, a: i32, b: i32, l: i32, fpm: i32) -> void {}

fn vmlallttq_laneq_f32_mf8_fpm(c: i32, a: i32, b: i32, l: i32, fpm: i32) -> void {}

fn test_features(a: i32, b: i32, u: i32, fpm: i32) -> void {
    vmlalbq_f16_mf8_fpm(a, u, u, fpm);
    vmlaltq_f16_mf8_fpm(a, u, u, fpm);
    vmlallbbq_f32_mf8_fpm(b, u, u, fpm);
    vmlallbtq_f32_mf8_fpm(b, u, u, fpm);
    vmlalltbq_f32_mf8_fpm(b, u, u, fpm);
    vmlallttq_f32_mf8_fpm(b, u, u, fpm);
}

fn test_imm(d: i32, c: i32, a: i32, b: i32, fpm: i32) -> void {
    vmlalbq_lane_f16_mf8_fpm(d, a, b, -1, fpm);
    vmlalbq_laneq_f16_mf8_fpm(d, a, a, -1, fpm);
    vmlaltq_lane_f16_mf8_fpm(d, a, b, -1, fpm);
    vmlaltq_laneq_f16_mf8_fpm(d, a, a, -1, fpm);

    vmlallbbq_lane_f32_mf8_fpm(c, a, b, -1, fpm);
    vmlallbbq_laneq_f32_mf8_fpm(c, a, a, -1, fpm);
    vmlallbtq_lane_f32_mf8_fpm(c, a, b, -1, fpm);
    vmlallbtq_laneq_f32_mf8_fpm(c, a, a, -1, fpm);
    vmlalltbq_lane_f32_mf8_fpm(c, a, b, -1, fpm);
    vmlalltbq_laneq_f32_mf8_fpm(c, a, a, -1, fpm);
    vmlallttq_lane_f32_mf8_fpm(c, a, b, -1, fpm);
    vmlallttq_laneq_f32_mf8_fpm(c, a, a, -1, fpm);
}

fn main() -> i32 {
    test_features(1, 2, 3, 4);
    test_imm(5, 6, 7, 8, 9);
    return 0;
}
