// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-fp8-intrinsics/acle_neon_fp8_fdot.c
// tags: sema aarch64
// review: ok
// c-note: upstream checks that the fp8 dot-product intrinsics require the
// fp8dot2/fp8dot4 target features and that the lane forms reject an out-of-range
// lane index. SafeC has no vector types and no target features, so each vector
// argument becomes an f32 scalar, `fpm_t` becomes i32, the intrinsics become
// scalar dot helpers (accumulate a + b * c), and a lane form returns 0 for a
// negative lane index to mirror the rejected range. main is added for the
// run-mode area.
fn dot3(a: f32, b: f32, c: f32) -> f32 {
    return a + b * c;
}

fn dot_lane(a: f32, b: f32, c: f32, lane: i32) -> f32 {
    if (lane < 0) {
        return 0.0;
    }
    return a + b * c;
}

fn vdot_f16_mf8_fpm(a: f32, b: f32, c: f32, fpm: i32) -> f32 {
    return dot3(a, b, c);
}
fn vdotq_f16_mf8_fpm(a: f32, b: f32, c: f32, fpm: i32) -> f32 {
    return dot3(a, b, c);
}
fn vdot_lane_f16_mf8_fpm(a: f32, b: f32, c: f32, lane: i32, fpm: i32) -> f32 {
    return dot_lane(a, b, c, lane);
}
fn vdot_laneq_f16_mf8_fpm(a: f32, b: f32, c: f32, lane: i32, fpm: i32) -> f32 {
    return dot_lane(a, b, c, lane);
}
fn vdotq_lane_f16_mf8_fpm(a: f32, b: f32, c: f32, lane: i32, fpm: i32) -> f32 {
    return dot_lane(a, b, c, lane);
}
fn vdotq_laneq_f16_mf8_fpm(a: f32, b: f32, c: f32, lane: i32, fpm: i32) -> f32 {
    return dot_lane(a, b, c, lane);
}

fn vdot_f32_mf8_fpm(a: f32, b: f32, c: f32, fpm: i32) -> f32 {
    return dot3(a, b, c);
}
fn vdotq_f32_mf8_fpm(a: f32, b: f32, c: f32, fpm: i32) -> f32 {
    return dot3(a, b, c);
}
fn vdot_lane_f32_mf8_fpm(a: f32, b: f32, c: f32, lane: i32, fpm: i32) -> f32 {
    return dot_lane(a, b, c, lane);
}
fn vdot_laneq_f32_mf8_fpm(a: f32, b: f32, c: f32, lane: i32, fpm: i32) -> f32 {
    return dot_lane(a, b, c, lane);
}
fn vdotq_lane_f32_mf8_fpm(a: f32, b: f32, c: f32, lane: i32, fpm: i32) -> f32 {
    return dot_lane(a, b, c, lane);
}
fn vdotq_laneq_f32_mf8_fpm(a: f32, b: f32, c: f32, lane: i32, fpm: i32) -> f32 {
    return dot_lane(a, b, c, lane);
}

fn test_features(vd4: f32, vd8: f32, va4: f32, va2: f32,
                 v8: f32, v16: f32, fpm: i32) -> void {
    var r: f32 = 0.0;
    r = vdot_f16_mf8_fpm(vd4, v8, v8, fpm);
    r = vdotq_f16_mf8_fpm(vd8, v16, v16, fpm);
    r = vdot_lane_f16_mf8_fpm(vd4, v8, v8, 3, fpm);
    r = vdot_laneq_f16_mf8_fpm(vd4, v8, v16, 7, fpm);
    r = vdotq_lane_f16_mf8_fpm(vd8, v16, v8, 3, fpm);
    r = vdotq_laneq_f16_mf8_fpm(vd8, v16, v16, 7, fpm);
    r = vdot_f32_mf8_fpm(va2, v8, v8, fpm);
    r = vdotq_f32_mf8_fpm(va4, v16, v16, fpm);
    r = vdot_lane_f32_mf8_fpm(va2, v8, v8, 1, fpm);
    r = vdot_laneq_f32_mf8_fpm(va2, v8, v16, 3, fpm);
    r = vdotq_lane_f32_mf8_fpm(va4, v16, v8, 1, fpm);
    r = vdotq_laneq_f32_mf8_fpm(va4, v16, v16, 3, fpm);
}

fn test_imm(vd4: f32, vd8: f32, va2: f32, va4: f32,
            v8: f32, v16: f32, fpm: i32) -> void {
    var r: f32 = 0.0;
    r = vdot_lane_f16_mf8_fpm(vd4, v8, v8, -1, fpm);
    r = vdot_laneq_f16_mf8_fpm(vd4, v8, v16, -1, fpm);
    r = vdotq_lane_f16_mf8_fpm(vd8, v16, v8, -1, fpm);
    r = vdotq_laneq_f16_mf8_fpm(vd8, v16, v16, -1, fpm);
    r = vdot_lane_f32_mf8_fpm(va2, v8, v8, -1, fpm);
    r = vdot_laneq_f32_mf8_fpm(va2, v8, v16, -1, fpm);
    r = vdotq_lane_f32_mf8_fpm(va4, v16, v8, -1, fpm);
    r = vdotq_laneq_f32_mf8_fpm(va4, v16, v16, -1, fpm);
}

fn main() -> i32 {
    return 0;
}
